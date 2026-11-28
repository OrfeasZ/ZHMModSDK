#include <Editor.h>
#include <functional>

#include "Logging.h"

#include <Glacier/EntityFactory.h>
#include <Glacier/ZSpatialEntity.h>
#include <Glacier/ZPhysics.h>
#include <Glacier/ZModule.h>
#include <Glacier/ZResource.h>
#include <Glacier/SExternalReferences.h>

#include <ResourceLib_HM3.h>

#include <queue>
#include <random>
#include <sstream>
#include <utility>

#include "Glacier/ZRoom.h"
#include "JsonHelpers.h"

class ZEntity;

namespace {
    // Mirrors the game's GetExposedEntity, which only resolves the first target (GetExposedEntities returns all); the offset is relative to the owner's ZEntityRef.
    ZEntityRef GetExposedEntity(ZEntityRef p_Entity, std::string_view p_Name) {
        if (!p_Entity || !p_Entity->GetType() || !p_Entity->GetType()->m_pExposedEntityData) {
            return {};
        }

        for (const auto& s_Exposed : *p_Entity->GetType()->m_pExposedEntityData) {
            if (std::string_view(s_Exposed.m_sExposedEntityName.c_str(), s_Exposed.m_sExposedEntityName.size()) != p_Name) {
                continue;
            }

            if (s_Exposed.m_aEntityOffsets.size() == 0) {
                return {};
            }

            const auto s_Target = reinterpret_cast<ZEntityImpl*>(
                reinterpret_cast<uintptr_t>(p_Entity.m_pObj) + s_Exposed.m_aEntityOffsets[0] - sizeof(uintptr_t)
            );

            ZEntityRef s_Ref;
            s_Target->GetID(s_Ref);
            return s_Ref;
        }

        return {};
    }

    EntitySelector WithoutExposedEntity(EntitySelector p_Selector) {
        p_Selector.ExposedEntity.reset();
        return p_Selector;
    }
}

ZEntityRef Editor::FindEntity(EntitySelector p_Selector) {
    if (p_Selector.ExposedEntity) {
        return GetExposedEntity(FindEntity(WithoutExposedEntity(p_Selector)), *p_Selector.ExposedEntity);
    }

    std::shared_lock s_Lock(m_CachedEntityTreeMutex);

    if (!m_CachedEntityTree) {
        return {};
    }

    // When TBLU hash is not set, we're selecting from spawned entities.
    if (!p_Selector.TbluHash.has_value()) {
        for (const ZEntityRef s_Entity : m_SpawnedEntities | std::views::keys) {
            if (s_Entity->GetType()->m_nEntityID == p_Selector.EntityId) {
                return s_Entity;
            }
        }

        return {};
    }

    const ZRuntimeResourceID s_TBLU = p_Selector.TbluHash.value();

    // Spawned entities that belong to this TBLU win over game entities with the same ID.
    {
        std::shared_lock s_OwnersLock(m_SpawnedEntityOwnersMutex);

        for (const auto& [s_Entity, s_OwnerTblu] : m_SpawnedEntityOwners) {
            if (s_OwnerTblu == s_TBLU && s_Entity->GetType()->m_nEntityID == p_Selector.EntityId) {
                return s_Entity;
            }
        }
    }

    // Otherwise we're selecting from the entity tree.

    // Keep track of a node that matched the entity ID, but not the TBLU.
    std::shared_ptr<EntityTreeNode> s_IdMatchedNode = nullptr;

    const auto [s_Begin, s_End] = m_CachedEntityTreeNodesById.equal_range(p_Selector.EntityId);

    for (auto s_It = s_Begin; s_It != s_End; ++s_It) {
        const auto& s_Node = s_It->second;
        bool s_Matches = s_Node->BlueprintFactory == s_TBLU;

        // If the TBLU doesn't match, then check the owner entity.
        if (!s_Matches) {
            const auto s_OwningEntity = s_Node->Entity.GetOwningEntity();

            if (s_OwningEntity && s_OwningEntity.GetBlueprintFactory()) {
                s_Matches = s_OwningEntity.GetBlueprintFactory()->m_ridResource == s_TBLU;
            }
        }

        // If it's not that either, try our own factory.
        if (!s_Matches) {
            const auto s_Factory = s_Node->Entity.GetBlueprintFactory();

            if (s_Factory) {
                s_Matches = s_Factory->m_ridResource == s_TBLU;
            }
        }

        // Found the node we're looking for!
        if (s_Matches) {
            return s_Node->Entity;
        }

        s_IdMatchedNode = s_Node;
    }

    if (s_IdMatchedNode) {
        return s_IdMatchedNode->Entity;
    }

    return {};
}

std::string Editor::GetCollisionHash(auto p_SelectedEntity) {
    if (const auto s_EntityType = p_SelectedEntity->GetType(); s_EntityType && s_EntityType->m_pPropertyData) {
        for (uint32_t i = 0; i < s_EntityType->m_pPropertyData->size(); ++i) {
            const SPropertyData* s_Property = &(*s_EntityType->m_pPropertyData)[i];
            const auto* s_PropertyInfo = s_Property->GetPropertyInfo();

            if (!s_PropertyInfo || !s_PropertyInfo->m_propertyInfo.m_Type)
                continue;

            const auto s_PropertyAddress =
                reinterpret_cast<uintptr_t>(p_SelectedEntity.m_pObj) + s_Property->m_nPropertyOffset;
            const uint16_t s_TypeSize = s_PropertyInfo->m_propertyInfo.m_Type->GetTypeInfo()->m_nTypeSize;
            const uint16_t s_TypeAlignment = s_PropertyInfo->m_propertyInfo.m_Type->GetTypeInfo()->m_nTypeAlignment;

            if (s_PropertyInfo->m_propertyInfo.m_Type->GetTypeInfo()->IsResource() ||
                s_PropertyInfo->m_nPropertyID != s_Property->m_nPropertyID) {
                // Some properties don't have a name for some reason. Try to find using RL.
                if (const auto [s_data, s_size] =
                    HM3_GetPropertyName(s_Property->m_nPropertyID); s_size > 0) {
                    if (const auto s_COLLISION_RESOURCE_ID_PROPERTY_NAME = "m_CollisionResourceID"; std::string(
                        s_data, s_size
                    ) != s_COLLISION_RESOURCE_ID_PROPERTY_NAME) {
                        continue;
                    }
                    // Get the value of the property.
                    auto* s_Data = (*Globals::MemoryManager)->m_pNormalAllocator->AllocateAligned(
                        s_TypeSize, s_TypeAlignment
                    );

                    if (s_PropertyInfo->m_propertyInfo.m_Flags & E_HAS_GETTER_SETTER) {
                        s_PropertyInfo->m_propertyInfo.m_PropertyGetter(
                            reinterpret_cast<void*>(s_PropertyAddress),
                            s_Data,
                            s_PropertyInfo->m_propertyInfo.m_nExtraData
                        );
                    }
                    else {
                        s_PropertyInfo->m_propertyInfo.m_Type->GetTypeInfo()->m_pTypeFunctions->placementCopyConstruct(
                            s_Data,
                            reinterpret_cast<void*>(s_PropertyAddress)
                        );
                    }
                    const auto* s_Resource = static_cast<ZResourcePtr*>(s_Data);
                    std::string s_ResourceName = "null";

                    if (s_Resource && s_Resource->m_nResourceIndex.val >= 0) {
                        s_ResourceName = fmt::format(
                            "{:08X}{:08X}", s_Resource->GetResourceInfo().rid.m_IDHigh,
                            s_Resource->GetResourceInfo().rid.m_IDLow
                        );
                    }

                    s_PropertyInfo->m_propertyInfo.m_Type->GetTypeInfo()->m_pTypeFunctions->destruct(s_Data);
                    (*Globals::MemoryManager)->m_pNormalAllocator->Free(s_Data);

                    if (std::strcmp(s_ResourceName.c_str(), "") != 0 && s_ResourceName.c_str() != nullptr &&
                        std::strcmp(s_ResourceName.c_str(), "null") != 0) {
                        return s_ResourceName;
                    }
                }
            }
        }
    }
    return "";
}

template <typename T>
std::unique_ptr<T, Editor::PropertyDeleter> Editor::GetProperty(ZEntityRef p_Entity, const SPropertyData* p_Property) {
    const auto* s_PropertyInfo = p_Property->GetPropertyInfo();
    const auto s_PropertyAddress =
        reinterpret_cast<uintptr_t>(p_Entity.m_pObj) + p_Property->m_nPropertyOffset;
    const uint16_t s_TypeSize = s_PropertyInfo->m_propertyInfo.m_Type->GetTypeInfo()->m_nTypeSize;
    const uint16_t s_TypeAlignment = s_PropertyInfo->m_propertyInfo.m_Type->GetTypeInfo()->m_nTypeAlignment;

    // Get the value of the property.
    T* s_Data =
        static_cast<T*>((*Globals::MemoryManager)->m_pNormalAllocator->
            AllocateAligned(s_TypeSize, s_TypeAlignment));

    if (s_PropertyInfo->m_propertyInfo.m_Flags & E_HAS_GETTER_SETTER) {
        s_PropertyInfo->m_propertyInfo.m_PropertyGetter(
            reinterpret_cast<void*>(s_PropertyAddress),
            s_Data,
            s_PropertyInfo->m_propertyInfo.m_nExtraData
        );
    }
    else {
        s_PropertyInfo->m_propertyInfo.m_Type->GetTypeInfo()->m_pTypeFunctions->placementCopyConstruct(
            s_Data, reinterpret_cast<void*>(s_PropertyAddress)
        );
    }

    return std::unique_ptr<T, PropertyDeleter>(
        s_Data,
        PropertyDeleter{ s_PropertyInfo->m_propertyInfo.m_Type }
    );
}

ZObjectRef Editor::GetPropertyValue(ZEntityRef p_Entity, const SPropertyData* p_Property) {
    const auto s_Data = GetProperty<void>(p_Entity, p_Property);

    ZObjectRef s_Value;
    s_Value.Assign(p_Property->GetPropertyInfo()->m_propertyInfo.m_Type, s_Data.get());

    return s_Value;
}

ZObjectRef Editor::MakeEntityRefArrayValue(STypeID* p_Type, const std::vector<ZEntityRef>& p_Entities) {
    const auto* s_TypeInfo = p_Type->GetTypeInfo();

    if (!s_TypeInfo->IsArray()) {
        throw std::runtime_error("Property is not an array.");
    }

    STypeID* s_ElementType = reinterpret_cast<const IArrayType*>(s_TypeInfo)->containerType.elementType;

    if (!s_ElementType->GetTypeInfo()->IsEntity()) {
        throw std::runtime_error("Property is not an array of entity references.");
    }

    ZObjectRef s_ArrayObj;

    if (std::string_view(s_ElementType->GetTypeInfo()->pszTypeName) == "ZEntityRef") {
        TArray<ZEntityRef> s_Array;

        for (const auto& s_Entity : p_Entities) {
            s_Array.push_back(s_Entity);
        }

        s_ArrayObj.Assign(p_Type, &s_Array);
    }
    else {
        TArray<TEntityRef<void>> s_Array;

        for (const auto& s_Entity : p_Entities) {
            const ZObjectRef s_Element = MakeEntityRefValue(s_ElementType, s_Entity);
            s_Array.push_back(*static_cast<const TEntityRef<void>*>(s_Element.GetData()));
        }

        s_ArrayObj.Assign(p_Type, &s_Array);
    }

    return s_ArrayObj;
}

ZObjectRef Editor::MakeEntityRefValue(STypeID* p_Type, ZEntityRef p_Entity) {
    const std::string_view s_TypeName = p_Type->GetTypeInfo()->pszTypeName;

    ZObjectRef s_EntityRefObj;

    if (s_TypeName == "ZEntityRef") {
        s_EntityRefObj.Assign(p_Type, &p_Entity);
    }
    else if (s_TypeName.starts_with("TEntityRef<") && s_TypeName.ends_with(">")) {
        constexpr std::string_view s_Prefix = "TEntityRef<";

        const std::string s_InterfaceTypeName(
            s_TypeName.substr(s_Prefix.size(), s_TypeName.size() - s_Prefix.size() - 1)
        );

        const auto s_InterfaceTypeID = (*Globals::TypeRegistry)->GetTypeID(s_InterfaceTypeName);

        if (!s_InterfaceTypeID) {
            throw std::runtime_error("Could not find entity interface type.");
        }

        TEntityRef<void> s_TypedEntityRef;
        s_TypedEntityRef.m_entityRef = p_Entity;

        if (p_Entity) {
            s_TypedEntityRef.m_pInterfaceRef = p_Entity.QueryInterface(s_InterfaceTypeID);

            if (!s_TypedEntityRef.m_pInterfaceRef) {
                throw std::runtime_error("Target entity does not implement the required interface.");
            }
        }

        s_EntityRefObj.Assign(p_Type, &s_TypedEntityRef);
    }
    else {
        throw std::runtime_error("Unsupported entity reference type.");
    }

    return s_EntityRefObj;
}

ZObjectRef Editor::MakeEntityRefsValue(STypeID* p_Type, const std::vector<ZEntityRef>& p_Entities) {
    if (p_Type->GetTypeInfo()->IsArray()) {
        return MakeEntityRefArrayValue(p_Type, p_Entities);
    }

    return MakeEntityRefValue(p_Type, p_Entities.empty() ? ZEntityRef() : p_Entities.front());
}

// Returns nullopt for a value that is neither an entity ref nor an array of them.
std::optional<std::vector<ZEntityRef>> Editor::GetEntityRefsFromValue(const ZObjectRef& p_Value) {
    const IType* s_TypeInfo = p_Value.GetTypeID()->GetTypeInfo();
    const bool s_IsArray = s_TypeInfo->IsArray();
    const IType* s_RefTypeInfo = s_IsArray
        ? reinterpret_cast<const IArrayType*>(s_TypeInfo)->containerType.elementType->GetTypeInfo()
        : s_TypeInfo;

    if (!s_RefTypeInfo->IsEntity()) {
        return std::nullopt;
    }

    const bool s_IsPlainRef = std::string_view(s_RefTypeInfo->pszTypeName) == "ZEntityRef";

    if (!s_IsArray) {
        return std::vector {
            s_IsPlainRef
                ? *static_cast<ZEntityRef*>(p_Value.GetData())
                : static_cast<TEntityRef<void>*>(p_Value.GetData())->m_entityRef
        };
    }

    std::vector<ZEntityRef> s_Entities;

    if (s_IsPlainRef) {
        for (const ZEntityRef& s_Entity : *static_cast<TArray<ZEntityRef>*>(p_Value.GetData())) {
            s_Entities.push_back(s_Entity);
        }
    }
    else {
        for (const TEntityRef<void>& s_Entity : *static_cast<TArray<TEntityRef<void>>*>(p_Value.GetData())) {
            s_Entities.push_back(s_Entity.m_entityRef);
        }
    }

    return s_Entities;
}

Quat Editor::GetQuatFromProperty(ZEntityRef p_Entity) {
    const std::string s_TransformPropertyName = "m_mTransform";
    const auto s_EntityType = p_Entity->GetType();

    for (uint32_t i = 0; i < s_EntityType->m_pPropertyData->size(); ++i) {
        const SPropertyData* s_Property = &(*s_EntityType->m_pPropertyData)[i];

        if (const auto* s_PropertyInfo = s_Property->GetPropertyInfo();
            s_PropertyInfo->m_propertyInfo.m_Type->GetTypeInfo()->IsResource() ||
            s_PropertyInfo->m_nPropertyID != s_Property->m_nPropertyID) {
            // Some properties don't have a name for some reason. Try to find using RL.

            if (const auto [s_data, s_size] =
                HM3_GetPropertyName(s_Property->m_nPropertyID); s_size > 0) {
                if (auto s_PropertyNameView = std::string_view(s_data, s_size);
                    s_PropertyNameView == s_TransformPropertyName) {
                    if (auto s_Data43 = GetProperty<SMatrix43>(p_Entity, s_Property)) {
                        auto s_Data = SMatrix(*s_Data43);
                        const auto s_Decomposed = s_Data.Decompose();
                        const auto s_Quat = s_Decomposed.Quaternion;
                        return s_Quat;
                    }
                }
            }
        }
        else if (s_PropertyInfo->m_pszPropertyName && s_PropertyInfo->m_pszPropertyName == s_TransformPropertyName) {
            if (auto s_Data43 = GetProperty<SMatrix43>(p_Entity, s_Property)) {
                auto s_Data = SMatrix(*s_Data43);
                const auto s_Decomposed = s_Data.Decompose();
                const auto s_Quat = s_Decomposed.Quaternion;
                return s_Quat;
            }
        }
    }

    return {};
}

Quat Editor::GetWorldQuat(const ZEntityRef p_Entity) {
    return GetParentQuat(p_Entity) * GetQuatFromProperty(p_Entity);
}

Quat Editor::GetParentQuat(const ZEntityRef p_Entity) {
    const auto* s_Entity = p_Entity.QueryInterface<ZSpatialEntity>();

    if (!s_Entity) {
        return {};
    }

    std::vector<Quat> s_ParentQuats;

    while (s_Entity->m_eidParent != NULL) {
        const TEntityRef<ZSpatialEntity> s_EidParent = s_Entity->m_eidParent;

        if (s_Entity == s_EidParent.m_pInterfaceRef) {
            throw std::runtime_error("Circular reference found!");
        }

        s_Entity = s_EidParent.m_pInterfaceRef;
        s_ParentQuats.push_back(GetQuatFromProperty(s_EidParent.m_entityRef));
    }

    if (s_ParentQuats.empty()) {
        return {};
    }

    std::ranges::reverse(s_ParentQuats);
    auto s_QuatIter = s_ParentQuats.begin();
    Quat s_Quat = *s_QuatIter;

    while (s_QuatIter != s_ParentQuats.end()) {
        if (s_QuatIter != s_ParentQuats.begin()) {
            s_Quat = s_Quat * *s_QuatIter;
        }

        ++s_QuatIter;
    }

    return s_Quat;
}

// Needs m_CachedEntityTreeMutex.
std::pair<std::string, std::string> Editor::FindRoomForEntity(
    const ZEntityRef p_Entity,
    const std::unordered_map<std::string, std::string>& p_RoomNameToFolderName
) {
    // ZEntityRef s_EntityRef = p_Entity.GetLogicalParent();
    auto s_EntityRef = p_Entity.GetProperty<TEntityRef<ZSpatialEntity>>("m_eidParent").Get().m_entityRef;

    // Climb up the parent hierarchy until we find a room entity
    while (s_EntityRef) {
        std::string s_EntityName = m_CachedEntityTreeMap.at(s_EntityRef)->Name;

        if (p_RoomNameToFolderName.count(s_EntityName)) {
            return std::make_pair(s_EntityName, p_RoomNameToFolderName.at(s_EntityName));
        }

        s_EntityRef = s_EntityRef.GetProperty<TEntityRef<ZSpatialEntity>>("m_eidParent").Get().m_entityRef;
    }

    // No room has been found, either dynamic entity or non tied to a room (see Miami for ex). Default to the entity's parent.
    return std::make_pair(m_CachedEntityTreeMap.at(p_Entity)->Parent.lock()->Name, "No_Room");
}

void Editor::FindAlocAndPrimForZGeomEntityNode(
    std::vector<NavKitMeshEntity>& p_Entities,
    const std::shared_ptr<EntityTreeNode>& p_Node,
    const TArray<SInterfaceData>& p_Interfaces,
    const char*& p_EntityType,
    const std::unordered_map<std::string, std::string>& p_RoomNameToFolderName,
    std::map<std::string, NavKitMatiTextures>& p_MatiTextures,
    std::map<std::string, std::vector<std::string>>& p_PrimMatis,
    bool p_OnlyCollidableMeshes
) {
    std::string s_AlocHash = GetCollisionHash(p_Node->Entity);

    if (p_OnlyCollidableMeshes && (s_AlocHash.empty() || s_AlocHash == "null")) {
        return;
    }

    for (auto s_Interface : p_Interfaces) {
        if (s_Interface.m_Type->GetTypeInfo() != nullptr) {
            p_EntityType = s_Interface.m_Type->GetTypeInfo()->pszTypeName;
            if (strcmp(p_EntityType, "ZPureWaterAspect") == 0) {
                return;
            }
        }
    }

    const ZGeomEntity* s_GeomEntity = p_Node->Entity.QueryInterface<ZGeomEntity>();

    if (ZResourceIndex s_GeomEntityResourceIndex(s_GeomEntity->m_ResourceID.m_nResourceIndex);
        s_GeomEntityResourceIndex.val != -1) {
        std::string s_EntityID = std::format("{:016x}", p_Node->Entity->GetType()->m_nEntityID);

        std::string s_TbluHashString =
            std::format("<{:08X}{:08X}>", p_Node->BlueprintFactory.m_IDHigh, p_Node->BlueprintFactory.m_IDLow);

        const auto s_PrimResourceInfo =
            (*Globals::ResourceContainer)->m_resources[s_GeomEntityResourceIndex.val];
        const auto s_PrimResourceId = s_PrimResourceInfo.rid.GetID();
        std::string s_PrimHash{ std::format("{:016X}", s_PrimResourceId) };

        TArray<uint8_t> s_Flags;
        TArray<ZResourceIndex> s_Indices;
        std::vector<std::string> s_MatiTextures;
        Functions::ZResourceContainer_GetResourceReferences->Call(
            *Globals::ResourceContainer, s_GeomEntityResourceIndex, s_Indices, s_Flags
        );
        std::vector<std::string> s_PrimMatis;

        for (auto s_MatiResourceIndex : s_Indices) {
            if (s_MatiResourceIndex.val == -1) {
                s_PrimMatis.push_back("");
                continue;
            }

            const ZRuntimeResourceID s_MatiRuntimeResourceID = (*Globals::ResourceContainer)->m_resources[s_MatiResourceIndex.val].rid;
            TResourcePtr<ZRenderMaterialInstance> s_MatiResource;
            Globals::ResourceManager->GetResourcePtr(s_MatiResource, s_MatiRuntimeResourceID, 0);
            const auto& s_RenderMaterialInstance = s_MatiResource.GetResource();

            std::string s_MatiHash = std::format("{:016X}", s_MatiRuntimeResourceID.GetID());
            std::string s_DiffuseTexturePropertyName;
            std::string s_NormalTexturePropertyName;
            std::string s_SpecularTexturePropertyName;
            NavKitMatiTextures s_MeshMatiTextures = NavKitMatiTextures();

            if (s_RenderMaterialInstance) {
                for (const auto& s_SemanticStringPair : s_RenderMaterialInstance->m_pEffect->m_SemanticStringPairs) {
                    if (s_SemanticStringPair.m_ShaderParameterName == "mapDiffuse") {
                        s_DiffuseTexturePropertyName = s_SemanticStringPair.m_MaterialPropertyName;
                    }

                    if (s_SemanticStringPair.m_ShaderParameterName == "mapNormal") {
                        s_NormalTexturePropertyName = s_SemanticStringPair.m_MaterialPropertyName;
                    }

                    if (s_SemanticStringPair.m_ShaderParameterName == "mapSpecular") {
                        s_SpecularTexturePropertyName = s_SemanticStringPair.m_MaterialPropertyName;
                    }
                }

                if (!s_RenderMaterialInstance->m_TextureInfo.empty()) {
                    uint32_t s_NormalTextureReferenceIndex = -1;
                    uint32_t s_SpecularTextureReferenceIndex = -1;
                    uint32_t s_DiffuseTextureReferenceIndex = -1;
                    const ZResourceContainer::SResourceInfo& s_MaterialInstanceResourceInfo = s_MatiResource.GetResourceInfo();

                    for (const auto& s_TextureInfo : s_RenderMaterialInstance->m_TextureInfo) {
                        if (s_TextureInfo.Name == s_DiffuseTexturePropertyName || s_TextureInfo.Name == "mapTexture2D_01") {
                            s_DiffuseTextureReferenceIndex = s_TextureInfo.nResourceOffset;
                        }
                        else if (s_TextureInfo.Name == s_NormalTexturePropertyName || s_TextureInfo.Name == "mapTexture2DNormal_01") {
                            s_NormalTextureReferenceIndex = s_TextureInfo.nResourceOffset;
                        }
                        else if (s_TextureInfo.Name == s_SpecularTexturePropertyName || s_TextureInfo.Name == "mapTexture2D_03") {
                            s_SpecularTextureReferenceIndex = s_TextureInfo.nResourceOffset;
                        }
                    }

                    if (s_DiffuseTextureReferenceIndex != -1) {
                        const uint32_t s_DiffuseTextureResourceIndex = (*Globals::ResourceContainer)->m_references[s_MaterialInstanceResourceInfo.firstReferenceIndex + s_DiffuseTextureReferenceIndex].index;
                        const ZRuntimeResourceID s_DiffuseTextureRuntimeResourceID = (*Globals::ResourceContainer)->m_resources[s_DiffuseTextureResourceIndex].rid;
                        s_MeshMatiTextures.m_DiffuseTextureHash = std::format("{:016X}", s_DiffuseTextureRuntimeResourceID.GetID());
                    }

                    if (s_NormalTextureReferenceIndex != -1) {
                        const uint32_t s_NormalTextureResourceIndex = (*Globals::ResourceContainer)->m_references[s_MaterialInstanceResourceInfo.firstReferenceIndex + s_NormalTextureReferenceIndex].index;
                        const ZRuntimeResourceID s_NormalTextureRuntimeResourceID = (*Globals::ResourceContainer)->m_resources[s_NormalTextureResourceIndex].rid;
                        s_MeshMatiTextures.m_NormalTextureHash = std::format("{:016X}", s_NormalTextureRuntimeResourceID.GetID());
                    }

                    if (s_SpecularTextureReferenceIndex != -1) {
                        const uint32_t s_SpecularTextureResourceIndex = (*Globals::ResourceContainer)->m_references[s_MaterialInstanceResourceInfo.firstReferenceIndex + s_SpecularTextureReferenceIndex].index;
                        const ZRuntimeResourceID s_SpecularTextureRuntimeResourceID = (*Globals::ResourceContainer)->m_resources[s_SpecularTextureResourceIndex].rid;
                        s_MeshMatiTextures.m_SpecularTextureHash = std::format("{:016X}", s_SpecularTextureRuntimeResourceID.GetID());
                    }
                }
            }

            p_MatiTextures[s_MatiHash] = s_MeshMatiTextures;
            s_PrimMatis.push_back(s_MatiHash);
        }

        p_PrimMatis[s_PrimHash] = s_PrimMatis;

        Logger::Debug(
            "[Editor] Found ALOC. ID: {} TBLU: {} PRIM: {} ALOC: {}",
            s_EntityID, s_TbluHashString, s_PrimHash, s_AlocHash
        );

        const Quat s_EntityQuat = GetQuatFromProperty(p_Node->Entity);

        Quat s_ParentQuat;
        try {
            s_ParentQuat = GetParentQuat(p_Node->Entity);
        }
        catch (const std::runtime_error&) {
            Logger::Error(
                "[Editor] Circular reference found! Skipping entity with ID: {} TBLU: {} PRIM: {} ALOC: {}",
                s_EntityID, s_TbluHashString, s_PrimHash, s_AlocHash
            );
            return;
        }

        Quat s_CombinedQuat;
        s_CombinedQuat = s_ParentQuat * s_EntityQuat;
        const auto [s_RoomName, s_FolderName] = Plugin()->FindRoomForEntity(p_Node->Entity, p_RoomNameToFolderName);
        auto s_Entity =
            NavKitMeshEntity(
                s_AlocHash,
                s_PrimHash,
                s_CombinedQuat,
                s_RoomName,
                s_FolderName,
                p_Node->Entity
            );
        p_Entities.push_back(s_Entity);
    }
}

void Editor::FindAlocAndPrimForZPrimitiveProxyEntityNode(
    std::vector<NavKitMeshEntity>& p_Entities,
    const std::shared_ptr<EntityTreeNode>& p_Node,
    const TArray<SInterfaceData>& p_Interfaces,
    const char*& s_EntityType,
    const std::unordered_map<std::string, std::string>& p_RoomNameToFolderName,
    std::map<std::string, NavKitMatiTextures>& p_MatiTextures,
    std::map<std::string, std::vector<std::string>>& p_PrimMatis,
    bool p_OnlyCollidableMeshes
) {
    std::string s_Id = std::format("{:016x}", p_Node->Entity->GetType()->m_nEntityID);
    std::string s_PrimHash =
        std::format("<{:08X}{:08X}>", p_Node->BlueprintFactory.m_IDHigh, p_Node->BlueprintFactory.m_IDLow);
    // TODO: Check if the prim hash is needed here

    if (std::string s_AlocHash = GetCollisionHash(p_Node->Entity);
        !p_OnlyCollidableMeshes || (!s_AlocHash.empty() && s_AlocHash != "null")) {
        bool s_Skip = false;

        for (auto s_Interface : p_Interfaces) {
            if (s_Interface.m_Type->GetTypeInfo() != nullptr) {
                s_EntityType = s_Interface.m_Type->GetTypeInfo()->pszTypeName;
                if (strcmp(s_EntityType, "ZPureWaterAspect") == 0) {
                    s_Skip = true;
                    break;
                }
            }
        }

        if (!s_Skip) {
            Logger::Debug(
                "[Editor] Found ALOC. ID: {} TBLU: {} ALOC: {}", s_Id, s_PrimHash, s_AlocHash
            );

            // s_NavKitMeshHashInfos.emplace_back(s_AlocHash, s_PrimHash);

            const Quat s_EntityQuat = GetQuatFromProperty(p_Node->Entity);
            Quat s_ParentQuat;

            try {
                s_ParentQuat = GetParentQuat(p_Node->Entity);
            }
            catch (std::runtime_error) {
                Logger::Error(
                    "[Editor] Circular reference found! Skipping entity with ID: {} TBLU: {} ALOC: {}", s_Id, s_PrimHash, s_AlocHash
                );
                return;
            }

            Quat s_CombinedQuat;
            s_CombinedQuat = s_ParentQuat * s_EntityQuat;
            const auto [s_RoomName, s_FolderName] = Plugin()->FindRoomForEntity(p_Node->Entity, p_RoomNameToFolderName);
            NavKitMeshEntity s_Entity =
                NavKitMeshEntity(
                    s_AlocHash,
                    s_PrimHash,
                    s_CombinedQuat,
                    s_RoomName,
                    s_FolderName,
                    p_Node->Entity
                );
            p_Entities.push_back(s_Entity);
        }
    }
}

void Editor::FindMeshes(
    const bool p_OnlyCollidableMeshes,
    const std::function<void(
        std::vector<NavKitMeshEntity>&,
        std::map<std::string, NavKitMatiTextures>&,
        std::map<std::string, std::vector<std::string>>&,
        bool)>& p_SendEntitiesCallback,
    const std::function<void()>& p_RebuiltCallback
) {
    bool s_ShouldRebuild;

    {
        std::shared_lock s_Lock(m_CachedEntityTreeMutex);
        s_ShouldRebuild = !m_CachedEntityTree;
    }

    if (s_ShouldRebuild) {
        p_RebuiltCallback();
        RebuildEntityTree();
    }

    std::vector<NavKitMeshEntity> s_Entities;
    std::map<std::string, NavKitMatiTextures> s_MatiTextures;
    std::map<std::string, std::vector<std::string>> s_PrimMatis;

    {
        std::shared_lock s_Lock(m_CachedEntityTreeMutex);

        // Create a queue and add the root to it.
        std::queue<std::shared_ptr<EntityTreeNode>> s_NodeQueue;
        s_NodeQueue.push(m_CachedEntityTree);

        // Rooms
        std::unordered_map<std::string, std::string> s_RoomNameToFolderName;
        for (const auto& s_RoomEntity : (*Globals::RoomManager)->m_RoomEntities) {
            ZEntityRef s_RoomEntityRef;
            s_RoomEntity->GetID(s_RoomEntityRef);

            const auto s_RoomNodeIt = m_CachedEntityTreeMap.find(s_RoomEntityRef);

            if (s_RoomNodeIt == m_CachedEntityTreeMap.end()) {
                continue;
            }

            const auto& s_RoomNode = s_RoomNodeIt->second;
            const auto s_ParentNode = s_RoomNode->Parent.lock();

            if (!s_ParentNode) {
                continue;
            }

            s_RoomNameToFolderName[s_RoomNode->Name] = s_ParentNode->Name;
        }

        // Keep iterating through the tree until we find all the ZGeomEntities.
        while (!s_NodeQueue.empty()) {
            // Send batches of 10 entities at a time so the client can start processing
            if (s_Entities.size() >= 10) {
                p_SendEntitiesCallback(s_Entities, s_MatiTextures, s_PrimMatis, false);
                // Once a batch has been sent, clear the entities vector to reduce memory usage
                s_Entities.clear();
            }

            auto s_Node = s_NodeQueue.front();
            s_NodeQueue.pop();

            if (s_Node->IsPendingDeletion.load(std::memory_order_acquire)) {
                continue;
            }

            const auto& s_Interfaces = *s_Node->Entity.GetEntity()->GetType()->m_pInterfaceData;

            const auto s_TypeInfo = s_Interfaces[0].m_Type->GetTypeInfo();

            if (!s_TypeInfo) {
                continue;
            }

            if (const char* s_EntityType = s_TypeInfo->pszTypeName; strcmp(s_EntityType, "ZGeomEntity") == 0) {
                FindAlocAndPrimForZGeomEntityNode(s_Entities, s_Node, s_Interfaces, s_EntityType, s_RoomNameToFolderName, s_MatiTextures, s_PrimMatis, p_OnlyCollidableMeshes);
            }
            else if (strcmp(s_EntityType, "ZPrimitiveProxyEntity") == 0) {
                FindAlocAndPrimForZPrimitiveProxyEntityNode(s_Entities, s_Node, s_Interfaces, s_EntityType, s_RoomNameToFolderName, s_MatiTextures, s_PrimMatis, p_OnlyCollidableMeshes);
            }

            // Add children to the queue.
            for (const auto& s_ChildNode : s_Node->Children | std::views::values) {
                if (IsSpecialEntityTreeNode(s_ChildNode->Entity) ||
                    s_ChildNode->IsDynamicEntity ||
                    s_ChildNode->IsPendingDeletion.load(std::memory_order_acquire)) {
                    continue;
                }

                s_NodeQueue.push(s_ChildNode);
            }
        }
    }

    p_SendEntitiesCallback(s_Entities, s_MatiTextures, s_PrimMatis, true);
}

std::vector<std::tuple<std::vector<std::string>, Quat, ZEntityRef>> Editor::FindEntitiesByType(
    const std::string& p_EntityType, const std::string& p_Hash
) {
    std::shared_lock s_Lock(m_CachedEntityTreeMutex);

    if (!m_CachedEntityTree) {
        return {};
    }

    std::vector<std::tuple<std::vector<std::string>, Quat, ZEntityRef>> s_Entities;

    Logger::Info("[Editor] Getting {} entities.", p_EntityType);

    // Create a queue and add the root to it.
    std::queue<std::shared_ptr<EntityTreeNode>> s_NodeQueue;
    s_NodeQueue.push(m_CachedEntityTree);

    // Keep iterating through the tree until we find the nodes we're looking for.
    while (!s_NodeQueue.empty()) {
        // Access the first node in the queue
        auto s_Node = s_NodeQueue.front();
        s_NodeQueue.pop();
        if (IsSpecialEntityTreeNode(s_Node->Entity) ||
            s_Node->IsDynamicEntity ||
            s_Node->IsPendingDeletion.load(std::memory_order_acquire)) {
            continue;
        }
        const auto& s_Interfaces = *s_Node->Entity.GetEntity()->GetType()->m_pInterfaceData;

        const auto s_TypeInfo = s_Interfaces[0].m_Type->GetTypeInfo();

        if (!s_TypeInfo) {
            continue;
        }

        if (const char* s_EntityType = s_TypeInfo->pszTypeName;
            strcmp(s_EntityType, p_EntityType.c_str()) == 0) {
            Quat s_CombinedQuat;

            try {
                s_CombinedQuat = GetWorldQuat(s_Node->Entity);
            }
            catch (const std::runtime_error&) {
                Logger::Error("[Editor] Circular reference found! Skipping entity.");
                continue;
            }

            s_Entities.emplace_back(
                std::vector{ p_Hash },
                s_CombinedQuat,
                s_Node->Entity
            );
        }

        // Add children to the queue.
        for (const auto& s_ChildNode : s_Node->Children | std::views::values) {
            s_NodeQueue.push(s_ChildNode);
        }
    }

    return s_Entities;
}

void Editor::SelectEntity(EntitySelector p_Selector, std::optional<std::string> p_ClientId) {
    auto s_Entity = FindEntity(p_Selector);

    if (s_Entity) {
        SelectEntityInternal(s_Entity, true, std::move(p_ClientId));
    }
    else {
        throw std::runtime_error("Could not find entity for the given selector.");
    }
}

void Editor::SetEntityTransform(
    EntitySelector p_Selector, SMatrix p_Transform, bool p_Relative, std::optional<std::string> p_ClientId
) {
    if (const auto s_Entity = FindEntity(p_Selector)) {
        SetEntityTransformInternal(s_Entity, p_Transform, p_Relative, std::move(p_ClientId), ChangeMode::External);
    }
    else {
        throw std::runtime_error("Could not find entity for the given selector.");
    }
}

void Editor::SpawnQnEntity(
    const std::string& p_QnJson, uint64_t p_EntityId, std::string p_Name, std::optional<std::string> p_ClientId
) {
    auto s_Scene = Globals::Hitman5Module->m_pEntitySceneContext->m_pScene;

    if (!s_Scene) {
        throw std::runtime_error("Scene is not yet loaded. Cannot spawn entities.");
    }

    // If entity is already spawned, destroy it first. Sub-entities of a template have their own IDs.
    for (const auto& [s_Entity, s_SpawnedEntity] : m_SpawnedEntities) {
        if (s_SpawnedEntity.Key() == SpawnedKey { .EntityId = p_EntityId }) {
            DestroyEntityInternal(s_Entity, p_ClientId, ChangeMode::External);
            break;
        }
    }

    TResourcePtr<ZTemplateEntityBlueprintFactory> s_BpFactory;
    TResourcePtr<ZTemplateEntityFactory> s_Factory;

    if (!SDK()->LoadQnEntity(p_QnJson, s_BpFactory, s_Factory)) {
        throw std::runtime_error("Failed to load entity from QN JSON.");
    }

    ZEntityRef s_SpawnedEnt;
    Functions::ZEntityManager_NewEntity->Call(
        Globals::EntityManager, s_SpawnedEnt, p_Name, s_Factory, s_Scene.m_entityRef, {}, p_EntityId
    );

    if (!s_SpawnedEnt) {
        throw std::runtime_error("[Editor] Could not spawn entity.");
    }

    Logger::Info(
        "[Editor] Spawned entity from rid {} with id {}!", s_Factory.GetResourceInfo().rid,
        s_SpawnedEnt->GetType()->m_nEntityID
    );

    SpawnedEntity s_SpawnedEntity { .Entity = s_SpawnedEnt, .Tree = CollectSpawnedTree(s_SpawnedEnt) };
    s_SpawnedEntity.Factory.emplace(s_Factory);

    DropSpawnedRootHistory({ .EntityId = p_EntityId });
    AddSpawnedEntity(std::move(s_SpawnedEntity), p_Name, std::move(p_ClientId));
}

void Editor::CreateEntityResources(const std::string& p_QnJson, std::optional<std::string> p_ClientId) {
    TResourcePtr<ZTemplateEntityBlueprintFactory> s_BpFactory;
    TResourcePtr<ZTemplateEntityFactory> s_Factory;

    if (!SDK()->LoadQnEntity(p_QnJson, s_BpFactory, s_Factory)) {
        throw std::runtime_error("Failed to load entity from QN JSON.");
    }
}

namespace {
    constexpr int c_SubEntityRoomBehaviourDelayFrames = 2;

    constexpr uint64_t c_NullResourceId = 0xFFFFFFFFFFFFFFFF;
    constexpr uint32_t c_RoomBehaviourPropertyId = Hash::Crc32("m_eRoomBehaviour");
    constexpr std::string_view c_NullEntityTemplateReference =
        R"({"entityID":18446744073709551615,"externalSceneIndex":-1,"entityIndex":-1,"exposedEntity":""})";

    std::string FormatResourceId(const ZRuntimeResourceID p_Id) {
        return std::format("{:016X}", p_Id.GetID());
    }

    bool IsResourceAvailable(const ZRuntimeResourceID p_Id) {
        return SDK()->GetChunkIndicesForRuntimeResourceId(p_Id).size() > 0 ||
            (*Globals::ResourceContainer)->m_indices.contains(p_Id);
    }

    ZRuntimeResourceID MakeGeneratedResourceId() {
        static std::mt19937_64 s_Random(std::random_device {}());

        while (true) {
            const ZRuntimeResourceID s_Id(s_Random() & 0x00FFFFFFFFFFFFFF);

            if (!IsResourceAvailable(s_Id)) {
                return s_Id;
            }
        }
    }

    std::string WriteResourceMeta(
        const ZRuntimeResourceID p_Id, std::string_view p_Type, const std::vector<ZRuntimeResourceID>& p_References
    ) {
        std::ostringstream s_Meta;

        s_Meta << "{";
        s_Meta << write_json("hash_value") << ":" << write_json(FormatResourceId(p_Id)) << ",";
        s_Meta << write_json("hash_resource_type") << ":" << write_json(p_Type) << ",";
        s_Meta << write_json("hash_reference_data") << ":[";

        for (size_t i = 0; i < p_References.size(); ++i) {
            if (i > 0) {
                s_Meta << ",";
            }

            s_Meta << "{" << write_json("hash") << ":" << write_json(FormatResourceId(p_References[i])) << ",";
            s_Meta << write_json("flag") << ":" << write_json("1F") << "}";
        }

        s_Meta << "]}";

        return s_Meta.str();
    }

    struct SubEntityResources {
        std::string FactoryJson;
        std::string FactoryMetaJson;
        std::string BlueprintJson;
        std::string BlueprintMetaJson;
    };

    std::string GetResourcePath(const ZRuntimeResourceID p_Id) {
        if (p_Id.GetID() == c_NullResourceId) {
            return {};
        }

        ZString s_Path;

        if (!SDK()->GetResourceID(p_Id, s_Path)) {
            throw std::runtime_error(std::format("Could not find the resource path of {}.", FormatResourceId(p_Id)));
        }

        return std::string(s_Path.c_str(), s_Path.size());
    }

    void WriteResource(
        std::ostream& p_Stream, const ZRuntimeResourceID p_Id, const bool p_IsPath,
        std::vector<ZRuntimeResourceID>& p_References
    ) {
        if (p_IsPath) {
            p_Stream << "{" << write_json("m_uri") << ":" << write_json(GetResourcePath(p_Id)) << "}";
            return;
        }

        uint64_t s_Index = c_NullResourceId;

        if (p_Id.GetID() != c_NullResourceId) {
            const auto s_It = std::ranges::find(p_References, p_Id);
            s_Index = s_It - p_References.begin();

            if (s_It == p_References.end()) {
                p_References.push_back(p_Id);
            }
        }

        p_Stream << "{" << write_json("m_IDHigh") << ":" << write_json(static_cast<uint32_t>(s_Index >> 32)) << ",";
        p_Stream << write_json("m_IDLow") << ":" << write_json(static_cast<uint32_t>(s_Index)) << "}";
    }

    void WriteTemplateProperties(
        std::ostream& p_Stream, const SubEntityToCreate& p_Entity, const bool p_PostInit,
        std::vector<ZRuntimeResourceID>& p_References
    ) {
        p_Stream << "[";

        bool s_First = true;

        for (const auto& s_Property : p_Entity.Properties) {
            if (s_Property.PostInit != p_PostInit) {
                continue;
            }

            if (!s_First) {
                p_Stream << ",";
            }

            s_First = false;

            p_Stream << "{" << write_json("nPropertyID") << ":" << write_json(s_Property.PropertyId) << ",";
            p_Stream << write_json("value") << ":{" << write_json("$type") << ":" << write_json(s_Property.Type) << ",";
            p_Stream << write_json("$val") << ":";

            if (!s_Property.Resources) {
                p_Stream << s_Property.DataJson;
            }
            else if (!s_Property.IsArray) {
                WriteResource(p_Stream, s_Property.Resources->front(), s_Property.IsResourcePath, p_References);
            }
            else {
                p_Stream << "[";

                for (size_t i = 0; i < s_Property.Resources->size(); ++i) {
                    if (i > 0) {
                        p_Stream << ",";
                    }

                    WriteResource(p_Stream, (*s_Property.Resources)[i], s_Property.IsResourcePath, p_References);
                }

                p_Stream << "]";
            }

            p_Stream << "}}";
        }

        p_Stream << "]";
    }

    ZSpatialEntity::ERoomBehaviour ParseRoomBehaviour(std::string_view p_DataJson, const uint64_t p_EntityId) {
        static const std::string s_TypeName(ZHMTypeName<ZSpatialEntity::ERoomBehaviour>);
        ZSpatialEntity::ERoomBehaviour s_RoomBehaviour;

        if (!HM3_JsonToGameStruct(
            s_TypeName.c_str(), p_DataJson.data(), p_DataJson.size(), &s_RoomBehaviour, sizeof(s_RoomBehaviour)
        )) {
            throw std::runtime_error(
                std::format("Sub-entity {:016x} has an unknown m_eRoomBehaviour {}.", p_EntityId, p_DataJson)
            );
        }

        return s_RoomBehaviour;
    }

    struct RoomBehaviourSwitch {
        std::optional<ZSpatialEntity::ERoomBehaviour> Requested;
    };

    // Static entities only join a room on a rebuild, so they spawn or switch to dynamic, then switch back.
    std::optional<RoomBehaviourSwitch> MakeRoomBehaviourDynamic(SubEntityToCreate& p_Entity) {
        const auto s_RoomBehaviour = std::ranges::find(
            p_Entity.Properties, c_RoomBehaviourPropertyId, &SubEntityProperty::PropertyId
        );

        if (s_RoomBehaviour == p_Entity.Properties.end()) {
            if (!std::ranges::contains(p_Entity.Properties, c_TransformPropertyId, &SubEntityProperty::PropertyId)) {
                return std::nullopt;
            }

            return RoomBehaviourSwitch {};
        }

        const auto s_Requested = ParseRoomBehaviour(s_RoomBehaviour->DataJson, p_Entity.EntityId);

        if (s_Requested == ZSpatialEntity::ERoomBehaviour::ROOM_DYNAMIC) {
            return std::nullopt;
        }

        s_RoomBehaviour->DataJson = "\"ROOM_DYNAMIC\"";

        return RoomBehaviourSwitch { .Requested = s_Requested };
    }

    // A template with the sub-entity as its only (root) entity.
    SubEntityResources WriteSubEntityResources(
        const SubEntityToCreate& p_Entity, const ZRuntimeResourceID p_FactoryId, const ZRuntimeResourceID p_BlueprintId
    ) {
        std::vector<ZRuntimeResourceID> s_FactoryReferences { p_BlueprintId, p_Entity.Factory };

        std::ostringstream s_Factory;

        s_Factory << "{";
        s_Factory << write_json("subType") << ":0,";
        s_Factory << write_json("blueprintIndexInResourceHeader") << ":0,";
        s_Factory << write_json("rootEntityIndex") << ":0,";
        s_Factory << write_json("subEntities") << ":[{";
        s_Factory << write_json("logicalParent") << ":" << c_NullEntityTemplateReference << ",";
        s_Factory << write_json("entityTypeResourceIndex") << ":1,";
        s_Factory << write_json("propertyValues") << ":";
        WriteTemplateProperties(s_Factory, p_Entity, false, s_FactoryReferences);
        s_Factory << "," << write_json("postInitPropertyValues") << ":";
        WriteTemplateProperties(s_Factory, p_Entity, true, s_FactoryReferences);
        s_Factory << "," << write_json("platformSpecificPropertyValues") << ":[]";
        s_Factory << "}],";
        s_Factory << write_json("propertyOverrides") << ":[],";
        s_Factory << write_json("externalSceneTypeIndicesInResourceHeader") << ":[]";
        s_Factory << "}";

        std::ostringstream s_Blueprint;

        s_Blueprint << "{";
        s_Blueprint << write_json("subType") << ":0,";
        s_Blueprint << write_json("rootEntityIndex") << ":0,";
        s_Blueprint << write_json("subEntities") << ":[{";
        s_Blueprint << write_json("logicalParent") << ":" << c_NullEntityTemplateReference << ",";
        s_Blueprint << write_json("entityTypeResourceIndex") << ":0,";
        s_Blueprint << write_json("entityId") << ":" << write_json(p_Entity.EntityId) << ",";
        s_Blueprint << write_json("editorOnly") << ":false,";
        s_Blueprint << write_json("entityName") << ":" << write_json(p_Entity.Name) << ",";
        s_Blueprint << write_json("propertyAliases") << ":[],";
        s_Blueprint << write_json("exposedEntities") << ":[],";
        s_Blueprint << write_json("exposedInterfaces") << ":[],";
        s_Blueprint << write_json("entitySubsets") << ":[]";
        s_Blueprint << "}],";
        s_Blueprint << write_json("externalSceneTypeIndicesInResourceHeader") << ":[],";
        s_Blueprint << write_json("pinConnections") << ":[],";
        s_Blueprint << write_json("inputPinForwardings") << ":[],";
        s_Blueprint << write_json("outputPinForwardings") << ":[],";
        s_Blueprint << write_json("overrideDeletes") << ":[],";
        s_Blueprint << write_json("pinConnectionOverrides") << ":[],";
        s_Blueprint << write_json("pinConnectionOverrideDeletes") << ":[]";
        s_Blueprint << "}";

        return {
            .FactoryJson = s_Factory.str(),
            .FactoryMetaJson = WriteResourceMeta(p_FactoryId, "TEMP", s_FactoryReferences),
            .BlueprintJson = s_Blueprint.str(),
            .BlueprintMetaJson = WriteResourceMeta(p_BlueprintId, "TBLU", { p_Entity.Blueprint }),
        };
    }
}

void Editor::CreateSubEntities(const std::vector<SubEntityToCreate>& p_Entities, std::optional<std::string> p_ClientId) {
    const auto s_Scene = Globals::Hitman5Module->m_pEntitySceneContext->m_pScene;

    if (!s_Scene) {
        throw std::runtime_error("Scene is not yet loaded. Cannot spawn entities.");
    }

    std::vector<SpawnedKey> s_BatchKeys;
    s_BatchKeys.reserve(p_Entities.size());

    for (const auto& s_Entity : p_Entities) {
        const SpawnedKey s_Key { s_Entity.OwnerTblu, s_Entity.EntityId };

        if (std::ranges::contains(s_BatchKeys, s_Key)) {
            throw std::runtime_error(std::format("Entity {:016x} is in the batch more than once.", s_Entity.EntityId));
        }

        s_BatchKeys.push_back(s_Key);
    }

    // A selector without a TBLU matches by entity ID alone, like FindEntity does for spawned entities.
    const auto s_FindInBatch = [&](const EntitySelector& p_Selector) -> std::optional<size_t> {
        const auto s_It = std::ranges::find_if(s_BatchKeys, [&](const SpawnedKey& p_Key) {
            return p_Key.EntityId == p_Selector.EntityId && (!p_Selector.TbluHash || p_Key.OwnerTblu == p_Selector.TbluHash);
        });

        if (s_It == s_BatchKeys.end()) {
            return std::nullopt;
        }

        return static_cast<size_t>(s_It - s_BatchKeys.begin());
    };

    std::vector<ZEntityRef> s_EntitiesToReplace;

    // Destroying a replaced entity also destroys the spawned entities under it.
    std::unordered_set<ZEntityType**> s_EntitiesToDestroy;

    {
        std::shared_lock s_Lock(m_CachedEntityTreeMutex);

        for (const auto& [s_Entity, s_SpawnedEntity] : m_SpawnedEntities) {
            if (std::ranges::contains(s_BatchKeys, s_SpawnedEntity.Key())) {
                s_EntitiesToReplace.push_back(s_Entity);
            }
        }

        std::vector<ZEntityRef> s_Roots = s_EntitiesToReplace;

        while (!s_Roots.empty()) {
            const ZEntityRef s_Root = s_Roots.back();
            s_Roots.pop_back();

            if (s_EntitiesToDestroy.contains(s_Root.m_pObj)) {
                continue;
            }

            const auto& s_Tree = m_SpawnedEntities.at(s_Root).Tree.Entities;
            s_EntitiesToDestroy.insert(s_Tree.begin(), s_Tree.end());

            const auto s_Children = FindSpawnedChildren(s_Root);
            s_Roots.insert(s_Roots.end(), s_Children.begin(), s_Children.end());
        }
    }

    const auto s_FindOutsideBatch = [&](const EntitySelector& p_Selector, const SubEntityToCreate& p_Entity) {
        const ZEntityRef s_Entity = FindEntity(p_Selector);

        if (!s_Entity) {
            throw std::runtime_error(
                std::format("Could not find entity {:016x} for sub-entity {:016x}.", p_Selector.EntityId, p_Entity.EntityId)
            );
        }

        if (s_EntitiesToDestroy.contains(s_Entity.m_pObj)) {
            throw std::runtime_error(
                std::format(
                    "Sub-entity {:016x} uses entity {:016x}, which this batch replaces or destroys with a replaced parent.",
                    p_Entity.EntityId, p_Selector.EntityId
                )
            );
        }

        return s_Entity;
    };

    std::vector<ZEntityRef> s_OutsideParents(p_Entities.size());

    for (size_t i = 0; i < p_Entities.size(); ++i) {
        const auto& s_Entity = p_Entities[i];

        for (const auto s_Resource : { s_Entity.Factory, s_Entity.Blueprint }) {
            if (!IsResourceAvailable(s_Resource)) {
                throw std::runtime_error(
                    std::format("Resource {} of sub-entity {:016x} does not exist.", FormatResourceId(s_Resource), s_Entity.EntityId)
                );
            }
        }

        for (const auto& s_Property : s_Entity.Properties) {
            if (!s_Property.Resources) {
                continue;
            }

            for (const auto s_Resource : *s_Property.Resources) {
                if (s_Property.IsResourcePath) {
                    GetResourcePath(s_Resource);
                }
                else if (s_Resource.GetID() != c_NullResourceId && !IsResourceAvailable(s_Resource)) {
                    throw std::runtime_error(
                        std::format(
                            "Resource {} of sub-entity {:016x} does not exist.", FormatResourceId(s_Resource), s_Entity.EntityId
                        )
                    );
                }
            }
        }

        if (!s_FindInBatch(s_Entity.Parent)) {
            s_OutsideParents[i] = s_FindOutsideBatch(s_Entity.Parent, s_Entity);
        }

        // Exposed entities are resolved per reference when applying, so a missing one only drops that reference.
        for (const auto& s_Reference : s_Entity.References) {
            for (const auto& s_Target : s_Reference.Targets) {
                if (s_Target && !s_FindInBatch(*s_Target)) {
                    s_FindOutsideBatch(WithoutExposedEntity(*s_Target), s_Entity);
                }
            }
        }
    }

    std::vector<SubEntityToCreate> s_TemplateEntities = p_Entities;
    std::vector<std::optional<RoomBehaviourSwitch>> s_RoomBehaviours(p_Entities.size());

    for (size_t i = 0; i < p_Entities.size(); ++i) {
        s_RoomBehaviours[i] = MakeRoomBehaviourDynamic(s_TemplateEntities[i]);
    }

    std::vector<size_t> s_SpawnOrder;
    enum class VisitState : uint8_t { Unvisited, Visiting, Visited };
    std::vector s_VisitState(p_Entities.size(), VisitState::Unvisited);

    const std::function<void(size_t)> s_Visit = [&](const size_t p_Index) {
        if (s_VisitState[p_Index] == VisitState::Visited) {
            return;
        }

        if (s_VisitState[p_Index] == VisitState::Visiting) {
            throw std::runtime_error(
                std::format("Sub-entity {:016x} is its own ancestor.", p_Entities[p_Index].EntityId)
            );
        }

        s_VisitState[p_Index] = VisitState::Visiting;

        if (const auto s_ParentIndex = s_FindInBatch(p_Entities[p_Index].Parent)) {
            s_Visit(*s_ParentIndex);
        }

        s_VisitState[p_Index] = VisitState::Visited;
        s_SpawnOrder.push_back(p_Index);
    };

    for (size_t i = 0; i < p_Entities.size(); ++i) {
        s_Visit(i);
    }

    struct GeneratedTemplate {
        TResourcePtr<ZTemplateEntityBlueprintFactory> BlueprintFactory;
        TResourcePtr<ZTemplateEntityFactory> Factory;
    };

    std::vector<GeneratedTemplate> s_Templates(p_Entities.size());

    for (size_t i = 0; i < p_Entities.size(); ++i) {
        const auto s_Resources = WriteSubEntityResources(
            s_TemplateEntities[i], MakeGeneratedResourceId(), MakeGeneratedResourceId()
        );

        if (!SDK()->LoadRtEntity(
            s_Resources.FactoryJson, s_Resources.FactoryMetaJson, s_Resources.BlueprintJson,
            s_Resources.BlueprintMetaJson, s_Templates[i].BlueprintFactory, s_Templates[i].Factory
        ) || s_Templates[i].Factory.m_nResourceIndex.val < 0) {
            throw std::runtime_error(
                std::format("Failed to create the template for sub-entity {:016x}.", p_Entities[i].EntityId)
            );
        }
    }

    for (const ZEntityRef s_Entity : s_EntitiesToReplace) {
        DestroyEntityInternal(s_Entity, p_ClientId, ChangeMode::External);
    }

    for (const auto& s_Key : s_BatchKeys) {
        DropSpawnedRootHistory(s_Key);
    }

    std::vector<ZEntityRef> s_SpawnedEntities(p_Entities.size());

    for (const size_t i : s_SpawnOrder) {
        const auto& s_Entity = p_Entities[i];
        const auto s_ParentIndex = s_FindInBatch(s_Entity.Parent);
        ZEntityRef s_Parent = s_ParentIndex ? s_SpawnedEntities[*s_ParentIndex] : s_OutsideParents[i];

        if (s_ParentIndex && s_Entity.Parent.ExposedEntity) {
            s_Parent = GetExposedEntity(s_Parent, *s_Entity.Parent.ExposedEntity);

            if (!s_Parent) {
                throw std::runtime_error(
                    std::format(
                        "Parent {:016x} of sub-entity {:016x} has no exposed entity {}.", s_Entity.Parent.EntityId,
                        s_Entity.EntityId, *s_Entity.Parent.ExposedEntity
                    )
                );
            }
        }

        ZEntityRef s_SpawnedEnt;
        Functions::ZEntityManager_NewEntity->Call(
            Globals::EntityManager, s_SpawnedEnt, s_Entity.Name, s_Templates[i].Factory, s_Parent, {}, s_Entity.EntityId
        );

        if (!s_SpawnedEnt) {
            throw std::runtime_error(std::format("Could not spawn sub-entity {:016x}.", s_Entity.EntityId));
        }

        SpawnedEntity s_SpawnedEntity {
            .Entity = s_SpawnedEnt,
            .OwnerTblu = s_Entity.OwnerTblu,
            .Tree = CollectSpawnedTree(s_SpawnedEnt),
        };
        s_SpawnedEntity.Factory.emplace(s_Templates[i].Factory);

        if (s_RoomBehaviours[i] && s_SpawnedEnt.QueryInterface<ZSpatialEntity>()) {
            auto s_RoomBehaviour = s_RoomBehaviours[i]->Requested;

            if (!s_RoomBehaviour) {
                const auto s_Spawned = s_SpawnedEnt.GetProperty<ZSpatialEntity::ERoomBehaviour>("m_eRoomBehaviour").Get();

                if (s_Spawned != ZSpatialEntity::ERoomBehaviour::ROOM_DYNAMIC) {
                    s_SpawnedEnt.SetProperty("m_eRoomBehaviour", ZSpatialEntity::ERoomBehaviour::ROOM_DYNAMIC);
                    s_RoomBehaviour = s_Spawned;
                }
            }

            if (s_RoomBehaviour) {
                s_SpawnedEntity.PendingRoomBehaviour = s_RoomBehaviour;
                s_SpawnedEntity.RoomBehaviourFrames = c_SubEntityRoomBehaviourDelayFrames;
            }
        }

        AddSpawnedEntity(std::move(s_SpawnedEntity), s_Entity.Name, p_ClientId);
        s_SpawnedEntities[i] = s_SpawnedEnt;
    }

    Logger::Info("[Editor] Spawned {} sub-entities.", p_Entities.size());

    std::vector<std::string> s_Errors;

    for (const size_t i : s_SpawnOrder) {
        const auto& s_Entity = p_Entities[i];
        const ZEntityRef s_SpawnedEnt = s_SpawnedEntities[i];

        for (const auto& s_Reference : s_Entity.References) {
            try {
                const auto s_Property = s_SpawnedEnt->GetType()->FindProperty(s_Reference.PropertyId);

                if (!s_Property || !s_Property->m_pPropertyInfo->m_Type || !s_Property->GetPropertyInfo() ||
                    !s_Property->GetPropertyInfo()->m_propertyInfo.m_Type) {
                    throw std::runtime_error("the entity has no such property, or its type information is missing");
                }

                std::vector<ZEntityRef> s_Targets;

                for (const auto& s_Target : s_Reference.Targets) {
                    if (!s_Target) {
                        s_Targets.emplace_back();
                    }
                    else if (const auto s_TargetIndex = s_FindInBatch(*s_Target)) {
                        const auto s_BatchEntity = s_SpawnedEntities[*s_TargetIndex];
                        const auto s_TargetEntity = s_Target->ExposedEntity
                            ? GetExposedEntity(s_BatchEntity, *s_Target->ExposedEntity)
                            : s_BatchEntity;

                        if (!s_TargetEntity) {
                            throw std::runtime_error(
                                std::format(
                                    "entity {:016x} has no exposed entity {}", s_Target->EntityId, *s_Target->ExposedEntity
                                )
                            );
                        }

                        s_Targets.push_back(s_TargetEntity);
                    }
                    else if (const auto s_TargetEntity = FindEntity(*s_Target)) {
                        // An exposed entity can resolve into a tree this batch destroyed.
                        if (s_EntitiesToDestroy.contains(s_TargetEntity.m_pObj)) {
                            throw std::runtime_error(
                                std::format("entity {:016x} was destroyed by this batch", s_Target->EntityId)
                            );
                        }

                        s_Targets.push_back(s_TargetEntity);
                    }
                    else {
                        throw std::runtime_error(
                            s_Target->ExposedEntity
                                ? std::format(
                                      "entity {:016x} has no exposed entity {}", s_Target->EntityId, *s_Target->ExposedEntity
                                  )
                                : std::format("could not find entity {:016x}", s_Target->EntityId)
                        );
                    }
                }

                const auto s_PropertyType = s_Property->GetPropertyInfo()->m_propertyInfo.m_Type;
                const ZObjectRef s_Value = s_Reference.IsArray
                    ? MakeEntityRefArrayValue(s_PropertyType, s_Targets)
                    : MakeEntityRefValue(s_PropertyType, s_Targets.front());

                SetPropertyValueInternal(s_SpawnedEnt, s_Reference.PropertyId, s_Value, p_ClientId, ChangeMode::Revert);
            }
            catch (const std::exception& e) {
                s_Errors.push_back(
                    std::format("{:016x} property {:08x}: {}", s_Entity.EntityId, s_Reference.PropertyId, e.what())
                );
            }
        }
    }

    // The factory's own root transform wins over the baked one, so it's set again once m_eidParent is set.
    for (const size_t i : s_SpawnOrder) {
        ZEntityRef s_SpawnedEnt = s_SpawnedEntities[i];
        const auto s_Transform = std::ranges::find(
            p_Entities[i].Properties, c_TransformPropertyId, &SubEntityProperty::PropertyId
        );

        if (s_Transform == p_Entities[i].Properties.end() || !s_SpawnedEnt.QueryInterface<ZSpatialEntity>()) {
            continue;
        }

        try {
            const auto s_Property = s_SpawnedEnt->GetType()->FindProperty(c_TransformPropertyId);

            if (!s_Property || !s_Property->GetPropertyInfo() || !s_Property->GetPropertyInfo()->m_propertyInfo.m_Type) {
                throw std::runtime_error("the entity has no m_mTransform type information");
            }

            const auto s_PropertyType = s_Property->GetPropertyInfo()->m_propertyInfo.m_Type;
            const auto* s_TypeInfo = s_PropertyType->GetTypeInfo();

            void* s_Data = (*Globals::MemoryManager)->m_pNormalAllocator->AllocateAligned(
                s_TypeInfo->m_nTypeSize, s_TypeInfo->m_nTypeAlignment
            );

            if (!HM3_JsonToGameStruct(
                s_TypeInfo->pszTypeName, s_Transform->DataJson.data(), s_Transform->DataJson.size(), s_Data,
                s_TypeInfo->m_nTypeSize
            )) {
                (*Globals::MemoryManager)->m_pNormalAllocator->Free(s_Data);
                throw std::runtime_error("unable to convert m_mTransform JSON to game struct");
            }

            ZObjectRef s_Value;
            s_Value.UNSAFE_Assign(s_PropertyType, s_Data);

            s_SpawnedEnt.SetProperty(c_TransformPropertyId, s_Value);
        }
        catch (const std::exception& e) {
            s_Errors.push_back(std::format("{:016x} m_mTransform: {}", p_Entities[i].EntityId, e.what()));
        }
    }

    if (!s_Errors.empty()) {
        std::string s_Message = "Spawned the sub-entities, but could not set some properties:";

        for (const auto& s_Error : s_Errors) {
            s_Message += "\n" + s_Error;
        }

        throw std::runtime_error(s_Message);
    }
}

void Editor::DestroyEntity(EntitySelector p_Selector, std::optional<std::string> p_ClientId) {
    if (const auto s_Entity = FindEntity(p_Selector)) {
        if (!m_SpawnedEntities.contains(s_Entity)) {
            throw std::runtime_error("Only spawned entities can be destroyed.");
        }

        DestroyEntityInternal(s_Entity, std::move(p_ClientId), ChangeMode::External);
    }
    else {
        throw std::runtime_error("Could not find entity for the given selector.");
    }
}

void Editor::SetEntityName(EntitySelector p_Selector, std::string p_Name, std::optional<std::string> p_ClientId) {
    if (const auto s_Entity = FindEntity(p_Selector)) {
        SetEntityNameInternal(s_Entity, p_Name, std::move(p_ClientId), ChangeMode::External);
    }
    else {
        throw std::runtime_error("Could not find entity for the given selector.");
    }
}

void Editor::SetEntityProperty(
    EntitySelector p_Selector, uint32_t p_PropertyId, std::string_view p_JsonValue,
    std::optional<std::string> p_ClientId
) {
    if (const auto s_Entity = FindEntity(p_Selector)) {
        auto s_EntityType = s_Entity->GetType();
        auto s_Property = s_EntityType->FindProperty(p_PropertyId);

        if (!s_Property) {
            throw std::runtime_error("Could not find property for the given ID.");
        }

        if (!s_Property->m_pPropertyInfo->m_Type ||
            !s_Property->GetPropertyInfo() ||
            !s_Property->GetPropertyInfo()->
            m_propertyInfo.m_Type) {
            throw std::runtime_error(
                "Unable to set this property because its type information is missing from the game."
            );
        }

        const auto s_PropertyInfo = s_Property->GetPropertyInfo();

        if (s_PropertyInfo->m_propertyInfo.m_Type->GetTypeInfo()->IsEntity()) {
            const auto s_PropertyType = s_PropertyInfo->m_propertyInfo.m_Type;

            ZEntityRef s_EntityRef;

            if (p_JsonValue != "null") {
                // Parse EntitySelector
                simdjson::ondemand::parser s_Parser;
                const auto s_EntitySelectorJson = simdjson::padded_string(p_JsonValue);
                simdjson::ondemand::document s_EntitySelectorMsg = s_Parser.iterate(s_EntitySelectorJson);

                const auto s_EntitySelector = EditorServer::ReadEntitySelector(s_EntitySelectorMsg);

                if (const auto s_TargetEntity = FindEntity(s_EntitySelector)) {
                    s_EntityRef = s_TargetEntity;
                }
                else {
                    throw std::runtime_error("Could not find entity for the given selector.");
                }
            }

            SetPropertyValueInternal(
                s_Entity, p_PropertyId, MakeEntityRefValue(s_PropertyType, s_EntityRef), std::move(p_ClientId),
                ChangeMode::External
            );
        }
        else if (const auto s_TypeInfo = s_PropertyInfo->m_propertyInfo.m_Type->GetTypeInfo();
            s_TypeInfo->IsArray() &&
            reinterpret_cast<const IArrayType*>(s_TypeInfo)->containerType.elementType->GetTypeInfo()->IsEntity()) {
            simdjson::ondemand::parser s_Parser;
            const auto s_ArrayJson = simdjson::padded_string(p_JsonValue);
            simdjson::ondemand::document s_ArrayDoc = s_Parser.iterate(s_ArrayJson);

            std::vector<ZEntityRef> s_Targets;

            for (simdjson::ondemand::value s_Element : s_ArrayDoc.get_array()) {
                if (s_Element.is_null()) {
                    s_Targets.emplace_back();
                    continue;
                }

                const auto s_Target = FindEntity(EditorServer::ReadEntitySelector(s_Element));

                if (!s_Target) {
                    throw std::runtime_error("Could not find entity for the given selector.");
                }

                s_Targets.push_back(s_Target);
            }

            SetPropertyValueInternal(
                s_Entity, p_PropertyId, MakeEntityRefArrayValue(s_PropertyInfo->m_propertyInfo.m_Type, s_Targets),
                std::move(p_ClientId), ChangeMode::External
            );
        }
        else if (s_TypeInfo->IsResource() ||
            (s_TypeInfo->IsArray() &&
                reinterpret_cast<const IArrayType*>(s_TypeInfo)->containerType.elementType->GetTypeInfo()->IsResource())) {
            throw std::runtime_error(
                std::format("Resource properties can't be set: {:08x} is {}.", p_PropertyId, s_TypeInfo->pszTypeName)
            );
        }
        else {
            const uint16_t s_TypeSize = s_PropertyInfo->m_propertyInfo.m_Type->GetTypeInfo()->m_nTypeSize;
            const uint16_t s_TypeAlignment = s_PropertyInfo->m_propertyInfo.m_Type->GetTypeInfo()->m_nTypeAlignment;
            const std::string s_TypeName = s_PropertyInfo->m_propertyInfo.m_Type->GetTypeInfo()->pszTypeName;

            void* s_Data = (*Globals::MemoryManager)->m_pNormalAllocator->AllocateAligned(
                s_TypeSize,
                s_TypeAlignment
            );

            const bool s_Success = HM3_JsonToGameStruct(
                s_TypeName.c_str(),
                p_JsonValue.data(),
                p_JsonValue.size(),
                s_Data,
                s_TypeSize
            );

            if (!s_Success) {
                (*Globals::MemoryManager)->m_pNormalAllocator->Free(s_Data);
                throw std::runtime_error(
                    std::format("Unable to convert JSON to game struct: {:08x} is {}.", p_PropertyId, s_TypeName)
                );
            }

            ZObjectRef s_DataObj;
            s_DataObj.UNSAFE_Assign(s_PropertyInfo->m_propertyInfo.m_Type, s_Data);

            SetPropertyValueInternal(s_Entity, p_PropertyId, s_DataObj, std::move(p_ClientId), ChangeMode::External);
        }
    }
    else {
        throw std::runtime_error("Could not find entity for the given selector.");
    }
}

void Editor::SignalEntityPin(EntitySelector p_Selector, uint32_t p_PinId, bool p_Output) {
    if (const auto s_Entity = FindEntity(p_Selector)) {
        OnSignalEntityPin(s_Entity, p_PinId, p_Output);
    }
    else {
        throw std::runtime_error("Could not find entity for the given selector.");
    }
}

void Editor::RebuildEntityTree() {
    UpdateEntities();
}

std::string Editor::GetEntityName(ZEntityRef p_Entity, bool p_WithID) {
    std::unordered_map<ZEntityRef, std::shared_ptr<EntityTreeNode>>::iterator it = m_CachedEntityTreeMap.find(*p_Entity->GetID(p_Entity));

    if (it == m_CachedEntityTreeMap.end()) {
        return "";
    }

    if (p_WithID) {
        return it->second->Name;
    }

    return it->second->Name.substr(0, it->second->Name.find_last_of(" (") - 1);
}