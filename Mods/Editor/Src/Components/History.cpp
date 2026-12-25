#include <Editor.h>

#include "Logging.h"

#include <Functions.h>
#include <Globals.h>
#include <Glacier/SExternalReferences.h>
#include <Glacier/ZModule.h>
#include <Glacier/ZScene.h>
#include <Glacier/ZSpatialEntity.h>

namespace {
    template <typename... Ts>
    struct Overloaded : Ts... {
        using Ts::operator()...;
    };
}

Editor::HistoryTarget Editor::MakeHistoryTarget(const ZEntityRef p_Entity) {
    std::shared_lock s_Lock(m_CachedEntityTreeMutex);

    const ZEntityRef s_Root = FindSpawnedRoot(p_Entity);

    if (!s_Root) {
        return { .Entity = p_Entity };
    }

    HistoryTarget s_Target { .SpawnedRoot = m_SpawnedEntities.at(s_Root).Key() };
    size_t s_Index = 0;

    ForEachEntityInTree(s_Root, [&](const ZEntityRef p_TreeEntity) {
        if (p_TreeEntity == p_Entity) {
            s_Target.TreeIndex = s_Index;
        }

        ++s_Index;
    });

    return s_Target;
}

ZEntityRef Editor::ResolveHistoryTarget(const HistoryTarget& p_Target) {
    if (!p_Target.SpawnedRoot) {
        return IsEntityInTree(p_Target.Entity) ? p_Target.Entity : ZEntityRef();
    }

    std::shared_lock s_Lock(m_CachedEntityTreeMutex);

    for (const auto& [s_Root, s_SpawnedEntity] : m_SpawnedEntities) {
        if (s_SpawnedEntity.Key() != *p_Target.SpawnedRoot) {
            continue;
        }

        ZEntityRef s_Entity;
        size_t s_Index = 0;

        ForEachEntityInTree(s_Root, [&](const ZEntityRef p_TreeEntity) {
            if (s_Index++ == p_Target.TreeIndex) {
                s_Entity = p_TreeEntity;
            }
        });

        return s_Entity;
    }

    return {};
}

Editor::HistoryValue Editor::MakeHistoryValue(const ZObjectRef& p_Value) {
    HistoryValue s_Value { .Value = p_Value };
    const auto s_EntityRefs = GetEntityRefsFromValue(p_Value);

    if (!s_EntityRefs || std::ranges::none_of(*s_EntityRefs, [](const ZEntityRef p_Entity) { return !!p_Entity; })) {
        return s_Value;
    }

    s_Value.EntityRefs.emplace();

    for (const ZEntityRef s_Entity : *s_EntityRefs) {
        s_Value.EntityRefs->push_back(s_Entity ? MakeHistoryTarget(s_Entity) : HistoryTarget {});
    }

    return s_Value;
}

std::optional<ZObjectRef> Editor::ResolveHistoryValue(const HistoryValue& p_Value) {
    if (!p_Value.EntityRefs) {
        return p_Value.Value;
    }

    const bool s_IsArray = p_Value.Value.GetTypeID()->GetTypeInfo()->IsArray();
    std::vector<ZEntityRef> s_Entities;

    for (const HistoryTarget& s_Target : *p_Value.EntityRefs) {
        const ZEntityRef s_Entity = ResolveHistoryTarget(s_Target);

        // An array keeps the refs whose entity still exists.
        if (!s_Entity && (s_Target.Entity || s_Target.SpawnedRoot)) {
            if (!s_IsArray) {
                return std::nullopt;
            }

            continue;
        }

        s_Entities.push_back(s_Entity);
    }

    try {
        return MakeEntityRefsValue(p_Value.Value.GetTypeID(), s_Entities);
    }
    catch (const std::exception&) {
        return std::nullopt;
    }
}

Editor::SpawnInfo Editor::MakeSpawnInfo(const SpawnedEntity& p_SpawnedEntity) {
    SpawnInfo s_Spawn {
        .Factory = *p_SpawnedEntity.Factory,
        .EntityId = p_SpawnedEntity.Entity->GetType()->m_nEntityID,
        .IsAsset = p_SpawnedEntity.IsAsset,
        .OwnerTblu = p_SpawnedEntity.OwnerTblu,
    };

    if (const auto s_It = m_EntityNames.find(p_SpawnedEntity.Entity); s_It != m_EntityNames.end()) {
        s_Spawn.Name = s_It->second;
    }

    if (const auto s_SpatialEntity = p_SpawnedEntity.Entity.QueryInterface<ZSpatialEntity>()) {
        s_Spawn.Transform = s_SpatialEntity->GetObjectToWorldMatrix();
    }

    return s_Spawn;
}

ZEntityRef Editor::SpawnEntityInternal(const SpawnInfo& p_Spawn) {
    const auto s_Scene = Globals::Hitman5Module->m_pEntitySceneContext->m_pScene;

    if (!s_Scene) {
        return {};
    }

    ZEntityRef s_Entity;
    SExternalReferences s_ExternalRefs;

    Functions::ZEntityManager_NewEntity->Call(
        Globals::EntityManager,
        s_Entity,
        p_Spawn.Name,
        p_Spawn.Factory,
        s_Scene.m_entityRef,
        s_ExternalRefs,
        p_Spawn.EntityId
    );

    if (!s_Entity) {
        Logger::Error("[Editor] Failed to spawn entity {:016x}.", p_Spawn.EntityId);
        return {};
    }

    if (const auto s_SpatialEntity = s_Entity.QueryInterface<ZSpatialEntity>()) {
        if (p_Spawn.IsAsset) {
            s_Entity.SetProperty("m_eRoomBehaviour", ZSpatialEntity::ERoomBehaviour::ROOM_DYNAMIC);
        }

        s_SpatialEntity->SetObjectToWorldMatrixFromEditor(p_Spawn.Transform);
    }

    RefreshStaticPhysicsAndObstacles(s_Entity);

    SpawnedEntity s_SpawnedEntity {
        .Entity = s_Entity,
        .IsAsset = p_Spawn.IsAsset,
        .OwnerTblu = p_Spawn.OwnerTblu,
        .Tree = CollectSpawnedTree(s_Entity),
    };
    s_SpawnedEntity.Factory.emplace(p_Spawn.Factory);

    AddSpawnedEntity(std::move(s_SpawnedEntity), p_Spawn.Name, std::nullopt);

    return s_Entity;
}

void Editor::PushHistory(HistoryEntry p_Entry) {
    std::scoped_lock s_Lock(m_ChangeQueueMutex);

    m_UndoHistory.push_back(std::move(p_Entry));
    m_RedoHistory.clear();

    while (m_UndoHistory.size() > static_cast<size_t>(m_MaxHistorySize)) {
        m_UndoHistory.pop_front();
    }
}

void Editor::DropHistory(const std::function<bool(const HistoryEntry&)>& p_ShouldDrop) {
    std::scoped_lock s_Lock(m_ChangeQueueMutex);

    std::erase_if(m_UndoHistory, p_ShouldDrop);
    std::erase_if(m_RedoHistory, p_ShouldDrop);
}

void Editor::DropPropertyHistory(const ZEntityRef p_Entity, const uint32_t p_PropertyId) {
    if (p_PropertyId == c_TransformPropertyId) {
        DropTransformHistory(p_Entity);
        return;
    }

    const HistoryTarget s_Target = MakeHistoryTarget(p_Entity);

    DropHistory([&](const HistoryEntry& p_Entry) {
        const auto* s_Change = std::get_if<PropertyHistoryEntry>(&p_Entry.Change);
        return s_Change && s_Change->Target == s_Target && s_Change->PropertyId == p_PropertyId;
    });
}

// Also drops m_mTransform edits from the property panel, which move the entity just the same.
void Editor::DropTransformHistory(const ZEntityRef p_Entity) {
    const HistoryTarget s_Target = MakeHistoryTarget(p_Entity);

    DropHistory([&](const HistoryEntry& p_Entry) {
        if (const auto* s_Change = std::get_if<TransformHistoryEntry>(&p_Entry.Change)) {
            return s_Change->Target == s_Target;
        }

        const auto* s_Change = std::get_if<PropertyHistoryEntry>(&p_Entry.Change);
        return s_Change && s_Change->Target == s_Target && s_Change->PropertyId == c_TransformPropertyId;
    });
}

void Editor::DropNameHistory(const ZEntityRef p_Entity) {
    const HistoryTarget s_Target = MakeHistoryTarget(p_Entity);

    DropHistory([&](const HistoryEntry& p_Entry) {
        const auto* s_Change = std::get_if<NameHistoryEntry>(&p_Entry.Change);
        return s_Change && s_Change->Target == s_Target;
    });
}

// A replaced tree can be laid out differently, so tree indices into the old one can't be trusted.
void Editor::DropSpawnedRootHistory(const SpawnedKey& p_SpawnedRoot) {
    const auto s_IsInRoot = [&](const HistoryTarget& p_Target) {
        return p_Target.SpawnedRoot == p_SpawnedRoot;
    };

    const auto s_RefersToRoot = [&](const HistoryValue& p_Value) {
        return p_Value.EntityRefs && std::ranges::any_of(*p_Value.EntityRefs, s_IsInRoot);
    };

    DropHistory([&](const HistoryEntry& p_Entry) {
        return std::visit(
            Overloaded {
                [&](const PropertyHistoryEntry& p_Change) {
                    return s_IsInRoot(p_Change.Target) || s_RefersToRoot(p_Change.OldValue) ||
                        s_RefersToRoot(p_Change.NewValue);
                },
                [&](const TransformHistoryEntry& p_Change) { return s_IsInRoot(p_Change.Target); },
                [&](const NameHistoryEntry& p_Change) { return s_IsInRoot(p_Change.Target); },
                [&](const SpawnHistoryEntry& p_Change) { return p_Change.Spawn.Key() == p_SpawnedRoot; },
                [&](const DestroyHistoryEntry& p_Change) { return p_Change.Spawn.Key() == p_SpawnedRoot; },
            },
            p_Entry.Change
        );
    });
}

// Returns false when the entry's entity is gone, so the caller drops it and tries the next one.
bool Editor::ApplyHistoryEntry(const HistoryEntry& p_Entry, const bool p_IsUndo) {
    return std::visit(
        Overloaded {
            [&](const PropertyHistoryEntry& p_Change) {
                const ZEntityRef s_Entity = ResolveHistoryTarget(p_Change.Target);
                const auto s_Value = ResolveHistoryValue(p_IsUndo ? p_Change.OldValue : p_Change.NewValue);

                if (!s_Entity || !s_Value) {
                    Logger::Warn("[Editor] Skipping a property change whose entity no longer exists.");
                    return false;
                }

                SetPropertyValueInternal(s_Entity, p_Change.PropertyId, *s_Value, std::nullopt, ChangeMode::Revert);
                return true;
            },
            [&](const TransformHistoryEntry& p_Change) {
                const ZEntityRef s_Entity = ResolveHistoryTarget(p_Change.Target);

                if (!s_Entity) {
                    Logger::Warn("[Editor] Skipping a transform change whose entity no longer exists.");
                    return false;
                }

                SetEntityTransformInternal(
                    s_Entity, p_IsUndo ? p_Change.OldTransform : p_Change.NewTransform, false, std::nullopt,
                    ChangeMode::Revert
                );
                return true;
            },
            [&](const NameHistoryEntry& p_Change) {
                const ZEntityRef s_Entity = ResolveHistoryTarget(p_Change.Target);

                if (!s_Entity) {
                    Logger::Warn("[Editor] Skipping a rename whose entity no longer exists.");
                    return false;
                }

                SetEntityNameInternal(
                    s_Entity, p_IsUndo ? p_Change.OldName : p_Change.NewName, std::nullopt, ChangeMode::Revert
                );
                return true;
            },
            [&](const SpawnHistoryEntry& p_Change) {
                return p_IsUndo ? DestroyHistorySpawn(p_Change.Spawn) : RespawnHistorySpawn(p_Change.Spawn, false);
            },
            [&](const DestroyHistoryEntry& p_Change) {
                if (!p_IsUndo) {
                    return DestroyHistorySpawn(p_Change.Spawn);
                }

                if (!RespawnHistorySpawn(p_Change.Spawn, true)) {
                    return false;
                }

                for (const auto& s_Reference : p_Change.ClearedReferences) {
                    ApplyHistoryEntry({ .Change = s_Reference }, true);
                }

                return true;
            },
        },
        p_Entry.Change
    );
}

bool Editor::DestroyHistorySpawn(const SpawnInfo& p_Spawn) {
    const ZEntityRef s_Existing = ResolveHistoryTarget({ .SpawnedRoot = p_Spawn.Key() });

    if (!s_Existing) {
        Logger::Warn("[Editor] Skipping the delete of entity {:016x}, which no longer exists.", p_Spawn.EntityId);
        return false;
    }

    DestroyEntityInternal(s_Existing, std::nullopt, ChangeMode::Revert);
    return true;
}

bool Editor::RespawnHistorySpawn(const SpawnInfo& p_Spawn, const bool p_ReplayEdits) {
    if (ResolveHistoryTarget({ .SpawnedRoot = p_Spawn.Key() })) {
        Logger::Warn("[Editor] Skipping the spawn of entity {:016x}, which already exists.", p_Spawn.EntityId);
        return false;
    }

    if (!SpawnEntityInternal(p_Spawn)) {
        return false;
    }

    // The entity comes back as its factory made it, so we apply its earlier edits again.
    if (p_ReplayEdits) {
        ReplayHistory(p_Spawn.Key());

        if (const ZEntityRef s_Entity = ResolveHistoryTarget({ .SpawnedRoot = p_Spawn.Key() })) {
            SetEntityTransformInternal(s_Entity, p_Spawn.Transform, false, std::nullopt, ChangeMode::Revert);
        }
    }

    return true;
}

void Editor::ReplayHistory(const SpawnedKey& p_SpawnedRoot) {
    std::vector<HistoryEntry> s_Entries;

    {
        std::scoped_lock s_Lock(m_ChangeQueueMutex);

        for (const auto& s_Entry : m_UndoHistory) {
            const HistoryTarget* s_Target = nullptr;

            if (const auto* s_Change = std::get_if<PropertyHistoryEntry>(&s_Entry.Change)) {
                s_Target = &s_Change->Target;
            }
            else if (const auto* s_Change = std::get_if<TransformHistoryEntry>(&s_Entry.Change)) {
                s_Target = &s_Change->Target;
            }

            if (s_Target && s_Target->SpawnedRoot == p_SpawnedRoot) {
                s_Entries.push_back(s_Entry);
            }
        }
    }

    for (const auto& s_Entry : s_Entries) {
        ApplyHistoryEntry(s_Entry, false);
    }
}

void Editor::Undo() {
    StepHistory(m_UndoHistory, m_RedoHistory, true);
}

void Editor::Redo() {
    StepHistory(m_RedoHistory, m_UndoHistory, false);
}

void Editor::StepHistory(std::deque<HistoryEntry>& p_From, std::deque<HistoryEntry>& p_To, const bool p_IsUndo) {
    while (true) {
        std::optional<HistoryEntry> s_Entry;

        {
            std::scoped_lock s_Lock(m_ChangeQueueMutex);

            if (p_From.empty()) {
                return;
            }

            s_Entry.emplace(std::move(p_From.back()));
            p_From.pop_back();
        }

        if (ApplyHistoryEntry(*s_Entry, p_IsUndo)) {
            std::scoped_lock s_Lock(m_ChangeQueueMutex);
            p_To.push_back(std::move(*s_Entry));
            return;
        }
    }
}

void Editor::HandleUndoKeys(const bool p_HasFocus) {
    // ImGui handles Ctrl+Z in text fields itself.
    if (!p_HasFocus || ImGui::GetIO().WantTextInput || ImGui::IsAnyItemActive() || ImGuizmo::IsUsing()) {
        return;
    }

    if (ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_Z)) {
        QueueTask([this] { Undo(); });
    }
    else if (ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_Y) ||
        ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiMod_Shift | ImGuiKey_Z)) {
        QueueTask([this] { Redo(); });
    }
}
