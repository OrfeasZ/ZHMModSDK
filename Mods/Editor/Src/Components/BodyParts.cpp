#include <Editor.h>

#include "Logging.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <ranges>

#include <Globals.h>
#include <Glacier/Hash.h>
#include <Glacier/ZGeomEntity.h>
#include <Glacier/ZResource.h>
#include <Glacier/ZSpatialEntity.h>
#include <ResourceLib_HM3.h>

// The parts of an outfit, such as its jacket and shoes, have no transform. The outfit draws their meshes on its bones, so
// we move a part by moving the vertices of its mesh.
static ZRenderPrimitiveResource* GetEntityMesh(const ZEntityRef p_Entity, ZRuntimeResourceID& p_MeshId) {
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

    p_MeshId = s_Mesh->GetResourceInfo().rid;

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
static ZRenderPrimitiveResource* GetBodyPartMesh(const ZEntityRef p_Entity, ZRuntimeResourceID& p_MeshId) {
    if (auto* s_Mesh = GetEntityMesh(p_Entity, p_MeshId)) {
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

        if (auto* s_Mesh = GetEntityMesh(s_SubEntity, p_MeshId)) {
            return s_Mesh;
        }
    }

    return nullptr;
}

std::optional<Editor::BodyPart> Editor::GetBodyPart(const ZEntityRef p_Entity) {
    if (!p_Entity || p_Entity.QueryInterface<ZSpatialEntity>()) {
        return std::nullopt;
    }

    ZRuntimeResourceID s_MeshId;
    auto* s_Mesh = GetBodyPartMesh(p_Entity, s_MeshId);

    if (!s_Mesh) {
        return std::nullopt;
    }

    for (ZEntityRef s_Parent = p_Entity.GetLogicalParent(); s_Parent; s_Parent = s_Parent.GetLogicalParent()) {
        if (auto* s_Outfit = s_Parent.QueryInterface<ZSpatialEntity>()) {
            return BodyPart {
                .Mesh = s_Mesh,
                .MeshId = s_MeshId,
                .Outfit = s_Outfit,
            };
        }
    }

    return std::nullopt;
}

static SPrimitiveBufferData& GetBufferData(const ZRenderPrimitiveResource* p_Mesh, const size_t p_Index) {
    return Globals::PrimitiveBufferData[p_Mesh->m_Primitives[p_Index].m_pObject->m_BufferDataIndex];
}

static bool HasRotationOrScale(const SMatrix& p_Transform) {
    const SMatrix s_Identity;

    return (p_Transform.XAxis - s_Identity.XAxis).Length3() > 1e-5f ||
        (p_Transform.YAxis - s_Identity.YAxis).Length3() > 1e-5f ||
        (p_Transform.ZAxis - s_Identity.ZAxis).Length3() > 1e-5f;
}

static bool IsSameScale(const SMatrix& p_A, const SMatrix& p_B) {
    const SVector3 s_A = p_A.GetScale();
    const SVector3 s_B = p_B.GetScale();

    return std::abs(s_A.x - s_B.x) < 1e-3f && std::abs(s_A.y - s_B.y) < 1e-3f && std::abs(s_A.z - s_B.z) < 1e-3f;
}

static bool IsSamePlacement(const SMatrix& p_A, const SMatrix& p_B) {
    const SMatrix s_A = Editor::WithoutScale(p_A);
    const SMatrix s_B = Editor::WithoutScale(p_B);

    return (s_A.XAxis - s_B.XAxis).Length3() < 1e-3f && (s_A.YAxis - s_B.YAxis).Length3() < 1e-3f &&
        (s_A.ZAxis - s_B.ZAxis).Length3() < 1e-3f && (s_A.Trans - s_B.Trans).Length3() < 1e-4f;
}

SMatrix Editor::WithoutScale(SMatrix p_Transform) {
    for (float4* s_Axis : { &p_Transform.XAxis, &p_Transform.YAxis, &p_Transform.ZAxis }) {
        *s_Axis = *s_Axis * (1.f / std::max(s_Axis->Length3(), 1e-9f));
    }

    return p_Transform;
}

static float4 DecodeNormal(const uint8_t* p_Data) {
    return { p_Data[0] / 127.5f - 1.f, p_Data[1] / 127.5f - 1.f, p_Data[2] / 127.5f - 1.f, 0.f };
}

// Leaves the fourth byte alone, as it isn't part of the direction.
static void EncodeNormal(uint8_t* p_Data, float4 p_Normal) {
    const float s_Length = p_Normal.Length3();

    if (s_Length < 1e-6f) {
        return;
    }

    p_Normal = p_Normal * (127.5f / s_Length);
    p_Data[0] = static_cast<uint8_t>(std::clamp(std::lround(p_Normal.x + 127.5f), 0L, 255L));
    p_Data[1] = static_cast<uint8_t>(std::clamp(std::lround(p_Normal.y + 127.5f), 0L, 255L));
    p_Data[2] = static_cast<uint8_t>(std::clamp(std::lround(p_Normal.z + 127.5f), 0L, 255L));
}

const Editor::ChangedMesh* Editor::FindChangedMesh(const ZRenderPrimitiveResource* p_Mesh) const {
    const auto s_It = m_ChangedMeshes.find(p_Mesh);

    if (s_It == m_ChangedMeshes.end() || s_It->second.Primitives.size() != p_Mesh->m_Primitives.size()) {
        return nullptr;
    }

    // The game can load another mesh in the same place once this one is unloaded.
    for (size_t i = 0; i < p_Mesh->m_Primitives.size(); ++i) {
        if (s_It->second.Primitives[i].Primitive != p_Mesh->m_Primitives[i].m_pObject) {
            return nullptr;
        }
    }

    return &s_It->second;
}

// The change to the part in the space of the outfit, which rotates and scales it around the middle of its mesh. The
// identity leaves the part as it is in the game's files.
SMatrix Editor::GetBodyPartLocalTransform(const BodyPart& p_BodyPart) const {
    std::scoped_lock s_Lock(m_ChangedMeshesMutex);
    const auto* s_Changed = FindChangedMesh(p_BodyPart.Mesh);

    return s_Changed ? s_Changed->Transform : SMatrix();
}

// The middle of the part's mesh before any change, in the space of the outfit.
float4 Editor::GetBodyPartCenter(const BodyPart& p_BodyPart) const {
    std::scoped_lock s_Lock(m_ChangedMeshesMutex);
    const auto* s_Changed = FindChangedMesh(p_BodyPart.Mesh);
    float4 s_Center = s_Changed
        ? s_Changed->Primitives[0].OriginalBias
        : GetBufferData(p_BodyPart.Mesh, 0).vPositionBias;
    s_Center.w = 0.f;

    return s_Center;
}

SMatrix Editor::GetBodyPartWorldTransform(const BodyPart& p_BodyPart) const {
    SMatrix s_Transform = GetBodyPartLocalTransform(p_BodyPart);
    s_Transform.Trans = s_Transform.Trans + GetBodyPartCenter(p_BodyPart);

    return s_Transform * p_BodyPart.Outfit->GetObjectToWorldMatrix();
}

// Reads the vertices of a mesh the first time it's rotated, scaled or reshaped.
bool Editor::ReadOriginalVertices(ChangedMesh& p_Changed) {
    std::vector<VertexBufferCopy::Range> s_Ranges;

    for (ChangedPrimitive& s_Changed : p_Changed.Primitives) {
        const SPrimitiveBufferData& s_BufferData = Globals::PrimitiveBufferData[s_Changed.BufferDataIndex];
        const auto* s_Layout = s_BufferData.m_pInputLayout;

        s_Changed.Streams.clear();

        if (!s_Layout || s_Layout->m_nNumElements > std::size(s_Layout->m_ElementDesc)) {
            return false;
        }

        for (uint32_t i = 0; i < s_Layout->m_nNumElements; ++i) {
            const auto& s_Element = s_Layout->m_ElementDesc[i];
            const std::string_view s_Name = s_Element.SemanticName ? s_Element.SemanticName : "";
            const bool s_IsPosition = s_Name == "POSITION";

            if (s_Element.SemanticIndex != 0 || s_Element.InputSlot >= std::size(s_BufferData.m_pVertexBuffers) ||
                (!s_IsPosition && s_Name != "NORMAL" && s_Name != "TANGENT" && s_Name != "BINORMAL")) {
                continue;
            }

            if (s_Element.Format !=
                (s_IsPosition ? DXGI_FORMAT_R16G16B16A16_SNORM : DXGI_FORMAT_R8G8B8A8_UNORM)) {
                Logger::Warn(
                    "[Editor] Can't rotate, scale or reshape a mesh with format {} for {}.",
                    static_cast<int>(s_Element.Format), s_Name
                );
                return false;
            }

            const auto* s_Buffer = s_BufferData.m_pVertexBuffers[s_Element.InputSlot];

            if (!s_Buffer || !s_Buffer->m_pResource || s_Buffer->m_nStride == 0) {
                return false;
            }

            auto s_Stream = std::ranges::find(s_Changed.Streams, s_Element.InputSlot, &VertexStream::Slot);

            if (s_Stream == s_Changed.Streams.end()) {
                s_Changed.Streams.push_back({ .Slot = s_Element.InputSlot, .Stride = s_Buffer->m_nStride });
                s_Stream = std::prev(s_Changed.Streams.end());

                s_Ranges.push_back({
                    .Resource = s_Buffer->m_pResource,
                    .Offset = s_Buffer->m_nOffset,
                    .Data = std::vector<uint8_t>(s_Buffer->m_nSize),
                });
            }

            if (s_IsPosition) {
                s_Stream->PositionOffset = s_Element.AlignedByteOffset;
            }
            else {
                (s_Name == "NORMAL" ? s_Stream->NormalOffset
                    : s_Name == "TANGENT" ? s_Stream->TangentOffset
                    : s_Stream->BinormalOffset) = s_Element.AlignedByteOffset;
            }
        }
    }

    if (s_Ranges.empty() || !m_VertexBufferCopy.Read(s_Ranges)) {
        return false;
    }

    size_t s_Range = 0;

    for (ChangedPrimitive& s_Changed : p_Changed.Primitives) {
        for (VertexStream& s_Stream : s_Changed.Streams) {
            s_Stream.Original = std::move(s_Ranges[s_Range++].Data);
        }
    }

    p_Changed.HasVertices = true;

    return true;
}

// The game only offsets and scales the positions of a mesh, so we rotate its vertices ourselves.
void Editor::WriteVertices(ChangedMesh& p_Changed) {
    const SMatrix& s_Transform = p_Changed.Transform;
    SMatrix s_NormalTransform = s_Transform;
    s_NormalTransform.Trans = float4(0.f, 0.f, 0.f, 1.f);
    s_NormalTransform = s_NormalTransform.Inverse().Transposed();

    const bool s_IsTransformed = HasRotationOrScale(s_Transform);
    std::vector<VertexBufferCopy::Range> s_Ranges;

    for (ChangedPrimitive& s_Changed : p_Changed.Primitives) {
        const bool s_IsChanged = s_IsTransformed || !s_Changed.Vertices.empty();

        if (!s_IsChanged && !s_Changed.IsRewritten) {
            continue;
        }

        s_Changed.IsRewritten = s_IsChanged;

        const SPrimitiveBufferData& s_BufferData = Globals::PrimitiveBufferData[s_Changed.BufferDataIndex];

        for (const VertexStream& s_Stream : s_Changed.Streams) {
            const auto* s_Buffer = s_BufferData.m_pVertexBuffers[s_Stream.Slot];

            if (!s_Buffer || s_Buffer->m_nSize != s_Stream.Original.size()) {
                return;
            }

            auto& s_Data = s_Ranges.emplace_back(
                s_Buffer->m_pResource, s_Buffer->m_nOffset, s_Stream.Original
            ).Data;

            if (!s_IsChanged) {
                continue;
            }

            const float4 s_Center = p_Changed.Primitives[0].OriginalBias;
            const float4 s_NewScale = s_Changed.Scale;
            const float4 s_Offset = s_Changed.OriginalBias - s_Center;

            std::vector<const MeshVertex*> s_Moved(s_Data.size() / s_Stream.Stride);

            for (const MeshVertex& s_Vertex : s_Changed.Vertices) {
                if (s_Vertex.Index < s_Moved.size()) {
                    s_Moved[s_Vertex.Index] = &s_Vertex;
                }
            }

            for (size_t i = 0; i + s_Stream.Stride <= s_Data.size(); i += s_Stream.Stride) {
                const MeshVertex* s_Vertex = s_Moved[i / s_Stream.Stride];

                if (s_Stream.PositionOffset) {
                    int16_t s_Position[4];
                    std::memcpy(s_Position, &s_Data[i + *s_Stream.PositionOffset], sizeof(s_Position));

                    const float4 s_Local = s_Vertex
                        ? s_Vertex->Position - s_Center
                        : float4(
                            s_Position[0] / 32767.f, s_Position[1] / 32767.f, s_Position[2] / 32767.f, 0.f
                        ) * s_Changed.OriginalScale + s_Offset;
                    const float4 s_New = s_Transform.WVectorRotate(s_Local);

                    const auto s_Encode = [](const float p_Value) {
                        return static_cast<int16_t>(std::clamp(std::lround(p_Value * 32767.f), -32767L, 32767L));
                    };

                    s_Position[0] = s_Encode(s_New.x / s_NewScale.x);
                    s_Position[1] = s_Encode(s_New.y / s_NewScale.y);
                    s_Position[2] = s_Encode(s_New.z / s_NewScale.z);
                    std::memcpy(&s_Data[i + *s_Stream.PositionOffset], s_Position, sizeof(s_Position));
                }

                if (s_Stream.NormalOffset) {
                    auto* s_Normal = &s_Data[i + *s_Stream.NormalOffset];
                    EncodeNormal(
                        s_Normal,
                        s_NormalTransform.WVectorRotate(s_Vertex ? s_Vertex->Normal : DecodeNormal(s_Normal))
                    );
                }

                if (s_Stream.TangentOffset) {
                    auto* s_Tangent = &s_Data[i + *s_Stream.TangentOffset];
                    EncodeNormal(
                        s_Tangent, s_Transform.WVectorRotate(s_Vertex ? s_Vertex->Tangent : DecodeNormal(s_Tangent))
                    );
                }

                if (s_Stream.BinormalOffset) {
                    auto* s_Binormal = &s_Data[i + *s_Stream.BinormalOffset];
                    EncodeNormal(
                        s_Binormal,
                        s_Transform.WVectorRotate(s_Vertex ? s_Vertex->Binormal : DecodeNormal(s_Binormal))
                    );
                }
            }
        }
    }

    if (!s_Ranges.empty()) {
        m_VertexBufferCopy.Write(s_Ranges);
    }
}

Editor::ChangedMesh& Editor::GetOrAddChangedMesh(const BodyPart& p_BodyPart) {
    if (!FindChangedMesh(p_BodyPart.Mesh)) {
        ChangedMesh s_Changed;

        for (size_t i = 0; i < p_BodyPart.Mesh->m_Primitives.size(); ++i) {
            const auto* s_Primitive = p_BodyPart.Mesh->m_Primitives[i].m_pObject;
            const auto& s_BufferData = GetBufferData(p_BodyPart.Mesh, i);

            s_Changed.Primitives.push_back({
                .Primitive = s_Primitive,
                .BufferDataIndex = s_Primitive->m_BufferDataIndex,
                .OriginalScale = s_BufferData.vPositionScale,
                .OriginalBias = s_BufferData.vPositionBias,
                .Scale = s_BufferData.vPositionScale,
            });
        }

        m_ChangedMeshes[p_BodyPart.Mesh] = std::move(s_Changed);
    }

    return m_ChangedMeshes[p_BodyPart.Mesh];
}

bool Editor::SetBodyPartLocalTransform(const BodyPart& p_BodyPart, const SMatrix& p_Transform) {
    std::scoped_lock s_Lock(m_ChangedMeshesMutex);
    ChangedMesh& s_Changed = GetOrAddChangedMesh(p_BodyPart);

    if (HasRotationOrScale(p_Transform) && (std::abs(p_Transform.Determinant()) < 1e-9f ||
        (!s_Changed.HasVertices && !ReadOriginalVertices(s_Changed)))) {
        return false;
    }

    s_Changed.Transform = p_Transform;
    ApplyMeshChanges(s_Changed);

    return true;
}

// Replaces the vertices of a part's mesh that are not where the game's files have them. All others go back there.
void Editor::SetBodyPartVertices(
    const EntitySelector p_Selector, const uint32_t p_Primitive, std::vector<MeshVertex> p_Vertices
) {
    const auto s_Entity = FindEntity(p_Selector);

    if (!s_Entity) {
        throw std::runtime_error("Could not find entity for the given selector.");
    }

    const auto s_BodyPart = GetBodyPart(s_Entity);

    if (!s_BodyPart) {
        throw std::runtime_error("The entity is not a part of an outfit.");
    }

    std::scoped_lock s_Lock(m_ChangedMeshesMutex);
    ChangedMesh& s_Changed = GetOrAddChangedMesh(*s_BodyPart);

    if (p_Primitive >= s_Changed.Primitives.size()) {
        throw std::runtime_error("The outfit part has no such primitive.");
    }

    if (!s_Changed.HasVertices && !ReadOriginalVertices(s_Changed)) {
        throw std::runtime_error("Could not read the vertices of the outfit part.");
    }

    ChangedPrimitive& s_Primitive = s_Changed.Primitives[p_Primitive];

    for (const VertexStream& s_Stream : s_Primitive.Streams) {
        const size_t s_Count = s_Stream.Original.size() / s_Stream.Stride;

        if (std::ranges::any_of(p_Vertices, [&](const MeshVertex& p_Vertex) { return p_Vertex.Index >= s_Count; })) {
            throw std::runtime_error("The outfit part has fewer vertices than the mesh it was given.");
        }
    }

    s_Primitive.Vertices = std::move(p_Vertices);
    ApplyMeshChanges(s_Changed);
}

void Editor::ApplyMeshChanges(ChangedMesh& p_Changed) {
    const SMatrix& s_Transform = p_Changed.Transform;
    const bool s_IsTransformed = HasRotationOrScale(s_Transform);

    // The positions are stored relative to the size of the mesh, so it must be large enough for any rotation.
    // Whole steps keep it the same during most of a drag.
    const float s_LargestScale = std::max({
        s_Transform.XAxis.Length3(), s_Transform.YAxis.Length3(), s_Transform.ZAxis.Length3()
    });
    const float4 s_Center = p_Changed.Primitives[0].OriginalBias;

    for (ChangedPrimitive& s_Primitive : p_Changed.Primitives) {
        auto& s_BufferData = Globals::PrimitiveBufferData[s_Primitive.BufferDataIndex];
        const bool s_IsChanged = s_IsTransformed || !s_Primitive.Vertices.empty();
        const float4 s_Middle = s_IsChanged ? s_Center : s_Primitive.OriginalBias;

        s_Primitive.Scale = s_Primitive.OriginalScale;

        if (s_IsChanged) {
            const float s_OriginalRadius = std::max(
                s_Primitive.OriginalScale.Length3() + (s_Primitive.OriginalBias - s_Center).Length3(), 1e-4f
            );
            float s_Radius = s_OriginalRadius;

            for (const MeshVertex& s_Vertex : s_Primitive.Vertices) {
                s_Radius = std::max(s_Radius, (s_Vertex.Position - s_Center).Length3());
            }

            s_Radius = s_OriginalRadius *
                std::exp2(std::ceil(std::log2(s_Radius / s_OriginalRadius * s_LargestScale) - 1e-4f));

            s_Primitive.Scale.x = s_Radius;
            s_Primitive.Scale.y = s_Radius;
            s_Primitive.Scale.z = s_Radius;
        }

        s_BufferData.vPositionScale = s_Primitive.Scale;
        s_BufferData.vPositionBias.x = s_Middle.x + s_Transform.Trans.x;
        s_BufferData.vPositionBias.y = s_Middle.y + s_Transform.Trans.y;
        s_BufferData.vPositionBias.z = s_Middle.z + s_Transform.Trans.z;
    }

    WriteVertices(p_Changed);
}

// Meshes can stay loaded when a level restarts, so we put them back.
void Editor::ResetBodyParts() {
    std::scoped_lock s_Lock(m_ChangedMeshesMutex);

    for (auto& s_Changed : m_ChangedMeshes | std::views::values) {
        if (!std::ranges::all_of(s_Changed.Primitives, [](const ChangedPrimitive& p_Primitive) {
            return Globals::PrimitiveBufferData[p_Primitive.BufferDataIndex].m_Primitive == p_Primitive.Primitive;
        })) {
            continue;
        }

        s_Changed.Transform = SMatrix();

        for (ChangedPrimitive& s_Primitive : s_Changed.Primitives) {
            s_Primitive.Vertices.clear();
        }

        ApplyMeshChanges(s_Changed);
    }

    m_ChangedMeshes.clear();
}

void Editor::SetBodyPartTransformInternal(
    ZEntityRef p_Entity, const BodyPart& p_BodyPart, const SMatrix& p_Transform, const bool p_Relative,
    std::optional<std::string> p_ClientId, const ChangeMode p_Mode
) {
    // The outfit can move during an edit and before an undo, so all of these are in its space.
    const ChangeKey s_Key { p_Entity };
    SMatrix s_OldTransform = GetBodyPartLocalTransform(p_BodyPart);
    SMatrix s_Transform = p_Transform;

    if (!p_Relative) {
        s_Transform = p_Transform * p_BodyPart.Outfit->GetObjectToWorldMatrix().Inverse();
        s_Transform.Trans = s_Transform.Trans - GetBodyPartCenter(p_BodyPart);
    }

    s_Transform.Trans.w = 1.f;

    if (p_Mode == ChangeMode::Preview) {
        if (!std::ranges::contains(m_EditStarts, s_Key, &EditStart::Key)) {
            m_EditStarts.push_back({ .Key = s_Key, .Transform = s_OldTransform });
        }
    }
    else if (const auto s_Start = TakeEditStart(s_Key)) {
        s_OldTransform = s_Start->Transform;

        if (p_Mode == ChangeMode::Revert) {
            s_Transform = s_OldTransform;
        }
    }

    if (!SetBodyPartLocalTransform(p_BodyPart, s_Transform)) {
        Logger::Warn("[Editor] Could not rotate or scale this outfit part.");
    }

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

    const SMatrix s_NewTransform = GetBodyPartLocalTransform(p_BodyPart);

    // GlacierKit only takes the last of several events, so we send just what changed.
    if (!IsSameScale(s_OldTransform, s_NewTransform)) {
        m_Server.OnBodyPartScaled(p_Entity, s_NewTransform.GetScale(), p_ClientId);
    }

    if (!IsSamePlacement(s_OldTransform, s_NewTransform)) {
        m_Server.OnEntityTransformChanged(p_Entity, std::move(p_ClientId));
    }
}

bool Editor::SetBodyPartProperty(
    ZEntityRef p_Entity, const uint32_t p_PropertyId, const std::string_view p_JsonValue,
    const std::optional<std::string>& p_ClientId
) {
    const bool s_IsScale = p_PropertyId == Hash::Crc32("m_PrimitiveScale");

    if (!s_IsScale && p_PropertyId != Hash::Crc32("m_mTransform")) {
        return false;
    }

    const auto s_BodyPart = GetBodyPart(p_Entity);

    if (!s_BodyPart) {
        return false;
    }

    const SMatrix s_OldTransform = GetBodyPartLocalTransform(*s_BodyPart);
    SMatrix s_Transform;
    SVector3 s_Scale;

    if (s_IsScale) {
        if (!HM3_JsonToGameStruct("SVector3", p_JsonValue.data(), p_JsonValue.size(), &s_Scale, sizeof(s_Scale))) {
            throw std::runtime_error("Unable to convert JSON to game struct.");
        }

        s_Transform = WithoutScale(s_OldTransform);
    }
    else {
        SMatrix43 s_Value;

        if (!HM3_JsonToGameStruct("SMatrix43", p_JsonValue.data(), p_JsonValue.size(), &s_Value, sizeof(s_Value))) {
            throw std::runtime_error("Unable to convert JSON to game struct.");
        }

        s_Scale = s_OldTransform.GetScale();
        s_Transform = WithoutScale(s_Value);
    }

    s_Transform.ScaleTransform(s_Scale);

    // GlacierKit sends back every change it receives, which must not end up in the history.
    if (!IsSameScale(s_OldTransform, s_Transform) || !IsSamePlacement(s_OldTransform, s_Transform)) {
        SetBodyPartTransformInternal(p_Entity, *s_BodyPart, s_Transform, true, p_ClientId, ChangeMode::Commit);
    }

    return true;
}
