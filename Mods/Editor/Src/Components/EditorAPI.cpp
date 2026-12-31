#include <Editor.h>
#include <cstring>
#include <functional>
#include <new>
#include <set>

#include "Logging.h"

#include <Glacier/EntityFactory.h>
#include <Glacier/ZSpatialEntity.h>
#include <Glacier/ZPhysics.h>
#include <Glacier/ZModule.h>
#include <Glacier/ZResource.h>
#include <Glacier/SExternalReferences.h>

#include <ResourceLib_HM3.h>

#include <utility>

class ZEntity;

ZEntityRef Editor::FindEntity(EntitySelector p_Selector) {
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

    // Otherwise we're selecting from the entity tree.
    const ZRuntimeResourceID s_TBLU = p_Selector.TbluHash.value();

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
        SetEntityTransformInternal(s_Entity, p_Transform, p_Relative, std::move(p_ClientId), ChangeMode::Commit);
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

    TResourcePtr<ZTemplateEntityBlueprintFactory> s_BpFactory;
    TResourcePtr<ZTemplateEntityFactory> s_Factory;

    if (!SDK()->LoadQnEntity(p_QnJson, s_BpFactory, s_Factory)) {
        throw std::runtime_error("Failed to load entity from QN JSON.");
    }

    if (!CanSpawnTemplate(s_Factory.GetResource(), p_Name, SpawnSource::QnEntity)) {
        throw std::runtime_error("Entity can't be spawned, because it could crash the game. See the log for the reason.");
    }

    // If entity is already spawned, destroy it. We do this last, so it's kept if the new one is rejected.
    for (const ZEntityRef s_Entity : m_SpawnedEntities | std::views::keys) {
        if (s_Entity->GetType()->m_nEntityID == p_EntityId) {
            DestroyEntityInternal(s_Entity, p_ClientId, ChangeMode::Commit);
            break;
        }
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

    SpawnInfo s_Spawn = MakeSpawnInfo(s_SpawnedEntity);
    s_Spawn.Name = p_Name;

    PushHistory({ .Change = SpawnHistoryEntry { std::move(s_Spawn) }, .ClientId = p_ClientId });

    AddSpawnedEntity(std::move(s_SpawnedEntity), p_Name, std::move(p_ClientId));
}

void Editor::CreateEntityResources(const std::string& p_QnJson, std::optional<std::string> p_ClientId) {
    TResourcePtr<ZTemplateEntityBlueprintFactory> s_BpFactory;
    TResourcePtr<ZTemplateEntityFactory> s_Factory;

    if (!SDK()->LoadQnEntity(p_QnJson, s_BpFactory, s_Factory)) {
        throw std::runtime_error("Failed to load entity from QN JSON.");
    }
}

void Editor::DestroyEntity(EntitySelector p_Selector, std::optional<std::string> p_ClientId) {
    if (const auto s_Entity = FindEntity(p_Selector)) {
        if (!m_SpawnedEntities.contains(s_Entity)) {
            throw std::runtime_error("Only spawned entities can be destroyed.");
        }

        DestroyEntityInternal(s_Entity, std::move(p_ClientId), ChangeMode::Commit);
    }
    else {
        throw std::runtime_error("Could not find entity for the given selector.");
    }
}

void Editor::SetEntityName(EntitySelector p_Selector, std::string p_Name, std::optional<std::string> p_ClientId) {
    if (const auto s_Entity = FindEntity(p_Selector)) {
        SetEntityNameInternal(s_Entity, p_Name, std::move(p_ClientId), ChangeMode::Commit);
    }
    else {
        throw std::runtime_error("Could not find entity for the given selector.");
    }
}

// Calls p_Visit for a value, and then for all the struct members and array elements inside it.
static void VisitValue(
    const STypeID* p_TypeID, void* p_Data, const std::function<void(const IType*, void*)>& p_Visit
) {
    // Types with these flags are pointers, and the value doesn't own what they point to.
    if (!p_TypeID || p_TypeID->m_nFlags == 2) {
        return;
    }

    const IType* s_Type = p_TypeID->GetTypeInfo();

    if (!s_Type || !s_Type->pszTypeName) {
        return;
    }

    p_Visit(s_Type, p_Data);

    if (s_Type->IsArray() || s_Type->IsFixedArray()) {
        const auto& s_Container = reinterpret_cast<const IArrayType*>(s_Type)->containerType;

        void* s_Iterator = s_Container.pVTab->begin(p_Data);
        void* s_End = s_Container.pVTab->end(p_Data);

        for (; s_Iterator != s_End; s_Iterator = s_Container.pVTab->next(p_Data, s_Iterator)) {
            VisitValue(s_Container.elementType, s_Iterator, p_Visit);
        }
    }
    else if (s_Type->IsClass() && !s_Type->IsEntity()) {
        const auto* s_ClassType = reinterpret_cast<const IClassType*>(s_Type);
        auto* s_Bytes = static_cast<uint8_t*>(p_Data);

        for (uint16_t i = 0; i < s_ClassType->m_nBaseClasses; ++i) {
            const SBaseClassInfo& s_BaseClass = s_ClassType->m_pBaseClasses[i];

            VisitValue(s_BaseClass.m_Type, s_Bytes + s_BaseClass.m_nOffset, p_Visit);
        }

        for (uint16_t i = 0; i < s_ClassType->m_nProperties; ++i) {
            const SPropertyInfo& s_Property = s_ClassType->m_pProperties[i].m_propertyInfo;

            // The extra data is only an offset for properties without a getter.
            if (!(s_Property.m_Flags & E_HAS_GETTER_SETTER)) {
                VisitValue(s_Property.m_Type, s_Bytes + s_Property.m_nExtraData, p_Visit);
            }
        }
    }
}

// Whether a type is a ZString, or a ZResourceID, which only consists of one.
static bool IsStringType(const IType* p_Type) {
    const std::string_view s_TypeName = p_Type->pszTypeName;

    return s_TypeName == "ZString" || s_TypeName == "ZResourceID";
}

static ZObjectRef MakeValueFromJson(STypeID* p_TypeID, std::string_view p_JsonValue) {
    const IType* s_Type = p_TypeID->GetTypeInfo();

    void* s_Data = (*Globals::MemoryManager)->m_pNormalAllocator->AllocateAligned(
        s_Type->m_nTypeSize,
        s_Type->m_nTypeAlignment
    );

    // ResourceLib assigns over the existing value, so there has to be a valid one.
    memset(s_Data, 0, s_Type->m_nTypeSize);

    if (s_Type->m_pTypeFunctions->placementConstruct) {
        s_Type->m_pTypeFunctions->placementConstruct(s_Data);
    }

    // ResourceLib can't free strings that were created by the game, so remove any that are there by default.
    VisitValue(p_TypeID, s_Data, [](const IType* p_Type, void* p_Value) {
        if (IsStringType(p_Type)) {
            auto* s_String = static_cast<ZString*>(p_Value);

            if (s_String->c_str()) {
                s_String->~ZString();
            }

            new(s_String) ZString();
        }
        else if (p_Type->IsArray() && !p_Type->IsFixedArray()) {
            const auto* s_ArrayType = reinterpret_cast<const IArrayType*>(p_Type);

            if (s_ArrayType->containerType.pVTab->getSize(p_Value) > 0) {
                s_ArrayType->setSize(p_Value, 0);
            }
        }
    });

    const bool s_Success = HM3_JsonToGameStruct(
        s_Type->pszTypeName,
        p_JsonValue.data(),
        p_JsonValue.size(),
        s_Data,
        s_Type->m_nTypeSize
    );

    if (!s_Success) {
        // ResourceLib can leave behind half-written arrays, which would crash if we tried to
        // destruct them. Anything it allocated for the value is leaked instead.
        (*Globals::MemoryManager)->m_pNormalAllocator->Free(s_Data);
        throw std::runtime_error("Unable to convert JSON to game struct.");
    }

    // Strings created by ResourceLib don't have a null terminator or the header that the game expects before
    // the text, so replace them with real ones. This is a set because the same string can be visited twice.
    std::set<ZString*> s_Strings;

    VisitValue(p_TypeID, s_Data, [&s_Strings](const IType* p_Type, void* p_Value) {
        if (IsStringType(p_Type)) {
            s_Strings.insert(static_cast<ZString*>(p_Value));
        }
    });

    for (ZString* s_String : s_Strings) {
        if (!s_String->IsAllocated()) {
            continue;
        }

        const std::string s_Text(s_String->ToStringView());

        HM3_GetAllocator()->Free(const_cast<char*>(s_String->c_str()));
        new(s_String) ZString();

        if (!s_Text.empty()) {
            *s_String = ZString(s_Text);
        }
    }

    ZObjectRef s_Value;
    s_Value.UNSAFE_Assign(p_TypeID, s_Data);

    return s_Value;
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
                ChangeMode::Commit
            );
        }
        else {
            SetPropertyValueInternal(
                s_Entity, p_PropertyId, MakeValueFromJson(s_PropertyInfo->m_propertyInfo.m_Type, p_JsonValue),
                std::move(p_ClientId), ChangeMode::Commit
            );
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