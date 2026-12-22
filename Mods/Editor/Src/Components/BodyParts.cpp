#include <Editor.h>

#include <Globals.h>
#include <Glacier/ZGeomEntity.h>
#include <Glacier/ZResource.h>
#include <Glacier/ZSpatialEntity.h>

// The parts of an outfit, such as its jacket and shoes, have no transform. The outfit draws their meshes on its bones, so
// we move a part by moving the vertices of its mesh.
static ZRenderPrimitiveResource* GetEntityMesh(const ZEntityRef p_Entity) {
    const auto s_Value = p_Entity.GetProperty<ZResourcePtr>("m_pMeshResource");

    if (s_Value.IsEmpty() || !s_Value.GetTypeID() || !s_Value.GetTypeID()->GetTypeInfo() ||
        !s_Value.GetTypeID()->GetTypeInfo()->IsResource()) {
        return nullptr;
    }

    const auto* s_Mesh = static_cast<const ZResourcePtr*>(s_Value.GetData());

    if (!s_Mesh || s_Mesh->m_nResourceIndex.val < 0 ||
        (*Globals::ResourceContainer)->m_resources[s_Mesh->m_nResourceIndex.val].resourceType != 'PRIM') {
        return nullptr;
    }

    auto* s_Resource = static_cast<ZRenderPrimitiveResource*>(s_Mesh->GetResourceData());

    if (!s_Resource || s_Resource->m_Primitives.size() == 0) {
        return nullptr;
    }

    return s_Resource;
}

// Finds the factory of an entity among the entities of p_Factory. Only spawned entities know their own factory.
static ZEntityBlueprintFactoryBase* FindBlueprintFactory(
    ZEntityBlueprintFactoryBase* p_Factory, const ZEntityRef p_Root, const ZEntityRef p_Entity
) {
    for (int i = 0; i < p_Factory->GetSubEntitiesCount(); ++i) {
        const ZEntityRef s_SubEntity = p_Factory->GetSubEntity(p_Root.m_pObj, i);
        auto* s_SubFactory = p_Factory->GetSubEntityBlueprint(i);

        if (!s_SubEntity || !s_SubFactory || s_SubFactory->GetSubEntitiesCount() == 0) {
            continue;
        }

        if (s_SubEntity == p_Entity) {
            return s_SubFactory;
        }

        if (auto* s_Found = FindBlueprintFactory(s_SubFactory, s_SubEntity, p_Entity)) {
            return s_Found;
        }
    }

    return nullptr;
}

// The root of a part's template can pass on the body part of an entity inside it instead of having the mesh itself.
static ZRenderPrimitiveResource* GetBodyPartMesh(const ZEntityRef p_Entity) {
    if (auto* s_Mesh = GetEntityMesh(p_Entity)) {
        return s_Mesh;
    }

    const auto* s_TypeID = (*Globals::TypeRegistry)->GetTypeID("ZBodyPartEntity");
    const auto* s_BodyPart = s_TypeID ? p_Entity.QueryInterface(s_TypeID) : nullptr;

    if (!s_BodyPart) {
        return nullptr;
    }

    auto* s_Factory = p_Entity.GetBlueprintFactory();

    if (!s_Factory) {
        const auto s_Spawned = p_Entity.GetClosestParentWithBlueprintFactory();
        s_Factory = s_Spawned ? FindBlueprintFactory(s_Spawned.GetBlueprintFactory(), s_Spawned, p_Entity) : nullptr;
    }

    if (!s_Factory) {
        return nullptr;
    }

    for (int i = 0; i < s_Factory->GetSubEntitiesCount(); ++i) {
        const ZEntityRef s_SubEntity = s_Factory->GetSubEntity(p_Entity.m_pObj, i);

        if (!s_SubEntity || s_SubEntity.QueryInterface(s_TypeID) != s_BodyPart) {
            continue;
        }

        if (auto* s_Mesh = GetEntityMesh(s_SubEntity)) {
            return s_Mesh;
        }
    }

    return nullptr;
}

std::optional<Editor::BodyPart> Editor::GetBodyPart(const ZEntityRef p_Entity) {
    if (!p_Entity || p_Entity.QueryInterface<ZSpatialEntity>()) {
        return std::nullopt;
    }

    auto* s_Mesh = GetBodyPartMesh(p_Entity);

    if (!s_Mesh) {
        return std::nullopt;
    }

    for (ZEntityRef s_Parent = p_Entity.GetLogicalParent(); s_Parent; s_Parent = s_Parent.GetLogicalParent()) {
        if (auto* s_Outfit = s_Parent.QueryInterface<ZSpatialEntity>()) {
            return BodyPart { .Mesh = s_Mesh, .Outfit = s_Outfit };
        }
    }

    return std::nullopt;
}

static SPrimitiveBufferData& GetBufferData(const ZRenderPrimitiveResource* p_Mesh, const size_t p_Index) {
    return Globals::PrimitiveBufferData[p_Mesh->m_Primitives[p_Index].m_pObject->m_BufferDataIndex];
}

// The middle of the part's mesh in the space of the outfit.
SMatrix Editor::GetBodyPartLocalTransform(const BodyPart& p_BodyPart) {
    SMatrix s_Transform;
    s_Transform.Trans = GetBufferData(p_BodyPart.Mesh, 0).vPositionBias;
    s_Transform.Trans.w = 1.f;

    return s_Transform;
}

SMatrix Editor::GetBodyPartWorldTransform(const BodyPart& p_BodyPart) {
    SMatrix s_Transform = p_BodyPart.Outfit->GetObjectToWorldMatrix();
    s_Transform.Trans = s_Transform.WVectorTransform(GetBodyPartLocalTransform(p_BodyPart).Trans);
    s_Transform.Trans.w = 1.f;

    return s_Transform;
}

void Editor::SetBodyPartLocalPosition(const BodyPart& p_BodyPart, const float4& p_Position) {
    const float4 s_Offset = p_Position - GetBodyPartLocalTransform(p_BodyPart).Trans;

    for (size_t i = 0; i < p_BodyPart.Mesh->m_Primitives.size(); ++i) {
        const auto* s_Primitive = p_BodyPart.Mesh->m_Primitives[i].m_pObject;
        auto& s_Position = Globals::PrimitiveBufferData[s_Primitive->m_BufferDataIndex].vPositionBias;

        // The game can use the same slot for another mesh once this one is unloaded.
        auto& s_Moved = m_MovedPrimitives[s_Primitive->m_BufferDataIndex];

        if (s_Moved.Primitive != s_Primitive) {
            s_Moved = { .Primitive = s_Primitive, .OriginalPosition = s_Position };
        }

        s_Position.x += s_Offset.x;
        s_Position.y += s_Offset.y;
        s_Position.z += s_Offset.z;
    }
}

// Meshes can stay loaded when a level restarts, so we put them back.
void Editor::ResetBodyParts() {
    for (const auto& [s_Index, s_Moved] : m_MovedPrimitives) {
        auto& s_BufferData = Globals::PrimitiveBufferData[s_Index];

        if (s_BufferData.m_Primitive == s_Moved.Primitive) {
            s_BufferData.vPositionBias = s_Moved.OriginalPosition;
        }
    }

    m_MovedPrimitives.clear();
}

void Editor::SetBodyPartTransformInternal(
    ZEntityRef p_Entity, const BodyPart& p_BodyPart, const SMatrix& p_Transform, const bool p_Relative,
    std::optional<std::string> p_ClientId, const ChangeMode p_Mode
) {
    // The outfit can move during an edit and before an undo, so all of these are in its space.
    const ChangeKey s_Key { p_Entity };
    SMatrix s_OldTransform = GetBodyPartLocalTransform(p_BodyPart);
    float4 s_Position = p_Relative
        ? p_Transform.Trans
        : p_BodyPart.Outfit->GetObjectToWorldMatrix().Inverse().WVectorTransform(p_Transform.Trans);

    if (p_Mode == ChangeMode::Preview) {
        if (!std::ranges::contains(m_EditStarts, s_Key, &EditStart::Key)) {
            m_EditStarts.push_back({ .Key = s_Key, .Transform = s_OldTransform });
        }
    }
    else if (const auto s_Start = TakeEditStart(s_Key)) {
        s_OldTransform = s_Start->Transform;

        if (p_Mode == ChangeMode::Revert) {
            s_Position = s_OldTransform.Trans;
        }
    }

    SetBodyPartLocalPosition(p_BodyPart, s_Position);

    if (p_Mode == ChangeMode::Preview) {
        return;
    }

    if (p_Mode == ChangeMode::Commit) {
        PushHistory({
            .Change = TransformHistoryEntry {
                .Target = MakeHistoryTarget(p_Entity),
                .OldTransform = s_OldTransform,
                .NewTransform = GetBodyPartLocalTransform(p_BodyPart),
                .IsRelative = true,
            },
            .ClientId = p_ClientId,
        });
    }

    m_Server.OnEntityTransformChanged(p_Entity, std::move(p_ClientId));
}
