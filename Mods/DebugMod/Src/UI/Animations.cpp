#include "DebugMod.h"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <map>
#include <unordered_map>

#include <IconsMaterialDesign.h>

#include <Glacier/ZActor.h>
#include <Glacier/ZMorpheme.h>
#include <Glacier/ZSequence.h>

#include "Hooks.h"
#include "Functions.h"
#include "Globals.h"
#include "Util/ImGuiUtils.h"

namespace {
    std::pair<std::map<uint32_t, double>, bool> ComputePoseContributors(
        std::vector<AnimationTraceEvent> s_AnimationTrace
    ) {
        // Replay buffer versions in execution order. The task stack reuses buffer
        // addresses, so a buffer address alone does not identify its source clip.
        std::sort(
            s_AnimationTrace.begin(),
            s_AnimationTrace.end(),
            [](const auto& p_Left, const auto& p_Right) {
                return p_Left.Order < p_Right.Order;
            }
        );

        std::map<uint32_t, double> s_PoseContributors;
        bool s_TraceComplete = false;

        if (!s_AnimationTrace.empty()) {
            const size_t s_EventCount = s_AnimationTrace.size();
            std::vector<int32_t> s_FirstParent(s_EventCount, -1);
            std::vector<int32_t> s_SecondParent(s_EventCount, -1);
            std::unordered_map<uintptr_t, int32_t> s_LatestWriter;
            int32_t s_FinalBlend = -1;

            for (size_t i = 0; i < s_EventCount; ++i) {
                const auto& s_Event = s_AnimationTrace[i];

                if (s_Event.IsBlend) {
                    if (const auto s_It = s_LatestWriter.find(s_Event.FirstBuffer);
                        s_It != s_LatestWriter.end()) {
                        s_FirstParent[i] = s_It->second;
                    }

                    if (const auto s_It = s_LatestWriter.find(s_Event.SecondBuffer);
                        s_It != s_LatestWriter.end()) {
                        s_SecondParent[i] = s_It->second;
                    }

                    s_FinalBlend = static_cast<int32_t>(i);
                }

                if (s_Event.OutputBuffer) {
                    s_LatestWriter[s_Event.OutputBuffer] = static_cast<int32_t>(i);
                }
            }

            if (s_FinalBlend >= 0) {
                const auto& s_Root = s_AnimationTrace[s_FinalBlend];
                const size_t s_BoneCount = s_Root.OutputAlpha.size();

                if (s_BoneCount > 0) {
                    s_TraceComplete = true;

                    std::vector<std::vector<double>> s_Demand(s_EventCount, std::vector<double>(s_BoneCount, 0.0));

                    for (size_t bone = 0; bone < s_BoneCount; ++bone) {
                        if (s_Root.OutputAlpha[bone] > 0.0001f) {
                            s_Demand[s_FinalBlend][bone] = 1.0;
                        }
                    }

                    for (int i = s_FinalBlend; i >= 0; --i) {
                        const auto& s_Event = s_AnimationTrace[i];

                        if (!s_Event.IsBlend) {
                            const bool s_HasDemand = std::any_of(
                                s_Demand[i].begin(), s_Demand[i].end(),
                                [](double p_Value) { return p_Value > 0.000001; }
                            );

                            if (!s_HasDemand) {
                                continue;
                            }

                            if (s_Event.OutputAlpha.size() != s_BoneCount) {
                                s_TraceComplete = false;
                                continue;
                            }

                            for (size_t bone = 0; bone < s_BoneCount; ++bone) {
                                if (s_Event.OutputAlpha[bone] > 0.0001f) {
                                    s_PoseContributors[s_Event.NodeID] += s_Demand[i][bone];
                                }
                            }

                            continue;
                        }

                        const bool s_HasDemand = std::any_of(
                            s_Demand[i].begin(), s_Demand[i].end(),
                            [](double p_Value) { return p_Value > 0.000001; }
                        );

                        if (!s_HasDemand) {
                            continue;
                        }

                        if (s_Event.FirstAlpha.size() != s_BoneCount ||
                            s_Event.SecondAlpha.size() != s_BoneCount ||
                            s_Event.OutputAlpha.size() != s_BoneCount ||
                            !std::isfinite(s_Event.Weight)) {
                            s_TraceComplete = false;
                            continue;
                        }

                        const auto& s_FirstAlpha = s_Event.InputsSwapped ? s_Event.SecondAlpha : s_Event.FirstAlpha;
                        const auto& s_SecondAlpha = s_Event.InputsSwapped ? s_Event.FirstAlpha : s_Event.SecondAlpha;
                        const int32_t s_FirstSource = s_Event.InputsSwapped ? s_SecondParent[i] : s_FirstParent[i];
                        const int32_t s_SecondSource = s_Event.InputsSwapped ? s_FirstParent[i] : s_SecondParent[i];

                        // A zero-weight task preserves its effective first input when the output alpha is unchanged.
                        if (std::abs(s_Event.Weight) <= 0.000001f &&
                            std::equal(s_FirstAlpha.begin(),
                                s_FirstAlpha.end(),
                                s_Event.OutputAlpha.begin(),
                                [](float p_First, float p_Output) {
                                    return std::abs(p_First - p_Output) <= 0.0001f;
                                }
                            )) {
                            if (s_FirstSource < 0) {
                                s_TraceComplete = false;
                            }
                            else {
                                for (size_t bone = 0; bone < s_BoneCount; ++bone) {
                                    s_Demand[s_FirstSource][bone] += s_Demand[i][bone];
                                }
                            }

                            continue;
                        }

                        if (s_Event.Operation != 1 && s_Event.Operation != 2) {
                            s_TraceComplete = false;
                            continue;
                        }

                        const double s_Weight = std::clamp(static_cast<double>(s_Event.Weight), 0.0, 1.0);

                        for (size_t bone = 0; bone < s_BoneCount; ++bone) {
                            const double s_Output = s_Event.OutputAlpha[bone];
                            const double s_Value = s_Demand[i][bone];

                            if (s_Value <= 0.000001 || s_Output <= 0.0001) {
                                continue;
                            }

                            const double s_First = s_FirstAlpha[bone];
                            const double s_Second = s_SecondAlpha[bone];

                            // Operation 1 layers the target; operation 2 interpolates the two alpha weighted poses.
                            const double s_FirstNumerator = s_Event.Operation == 1 ?
                                s_First * (1.0 - s_Weight * s_Second) :
                                s_First * (1.0 - s_Weight);
                            const double s_SecondNumerator = s_Weight * s_Second;

                            const auto s_Push = [&](int p_Parent, double p_Numerator) {
                                const double s_Share = s_Value * std::clamp(p_Numerator / s_Output, 0.0, 1.0);

                                if (s_Share <= 0.000001) {
                                    return;
                                }

                                if (p_Parent < 0) {
                                    s_TraceComplete = false;
                                }
                                else {
                                    s_Demand[p_Parent][bone] += s_Share;
                                }
                                };

                            s_Push(s_FirstSource, s_FirstNumerator);
                            s_Push(s_SecondSource, s_SecondNumerator);
                        }
                    }

                    for (auto s_It = s_PoseContributors.begin(); s_It != s_PoseContributors.end();) {
                        if (s_It->second <= 0.0001) {
                            s_It = s_PoseContributors.erase(s_It);
                        }
                        else {
                            ++s_It;
                        }
                    }
                }
            }
        }

        return { std::move(s_PoseContributors), s_TraceComplete };
    }
}

void DebugMod::DrawAnimationsWindow() {
    if (!m_ShowCurrentAnimationsWindow) {
        return;
    }

    ImGui::PushFont(SDK()->GetImGuiBlackFont());
    const auto s_IsWindowExpanded = ImGui::Begin(ICON_MD_PLAY_ARROW " Animations", &m_ShowCurrentAnimationsWindow);
    ImGui::PushFont(SDK()->GetImGuiRegularFont());

    if (!s_IsWindowExpanded) {
        ImGui::PopFont();
        ImGui::End();
        ImGui::PopFont();
        return;
    }

    struct ActorOption {
        uint64_t m_EntityID;
        ZActor* m_Actor;
        std::string m_Label;
    };

    std::vector<ActorOption> s_Actors;

    if (Globals::ActorManager) {
        const auto& s_Activated = Globals::ActorManager->m_activatedActors;
        s_Actors.reserve(s_Activated.size());

        for (const auto& s_Entry : s_Activated) {
            ZActor* s_Actor = s_Entry.m_pInterfaceRef;

            if (!s_Actor || !s_Actor->m_pMorphemeNetwork || !s_Actor->m_pMorphemeNetwork->m_pNetwork) {
                continue;
            }

            ZEntityRef s_Ref;
            s_Actor->GetID(s_Ref);

            if (!s_Ref || !s_Ref->GetType()) {
                continue;
            }

            const uint64_t s_ID = s_Ref->GetType()->m_nEntityID;
            const std::string s_Name = s_Actor->m_sActorName.size() ? s_Actor->m_sActorName.c_str() : "Actor";
            s_Actors.push_back({ s_ID, s_Actor, s_Name });
        }

        std::sort(s_Actors.begin(), s_Actors.end(),
            [](const ActorOption& p_Left, const ActorOption& p_Right) {
                return p_Left.m_Label == p_Right.m_Label ?
                    p_Left.m_EntityID < p_Right.m_EntityID :
                    p_Left.m_Label < p_Right.m_Label;
            });
    }

    const ActorOption* s_SelectedActor = nullptr;

    for (const auto& s_Option : s_Actors) {
        if (s_Option.m_EntityID == m_SelectedAnimationActorID) {
            s_SelectedActor = &s_Option;
            break;
        }
    }

    if (m_SelectedAnimationActorID && !s_SelectedActor) {
        m_SelectedAnimationActorID = 0;
        m_AnimationActorInput = "Player";
    }

    std::vector<ActorOption> s_Options;
    s_Options.reserve(s_Actors.size() + 1);
    s_Options.push_back({ 0, nullptr, "Player" });
    s_Options.insert(s_Options.end(), s_Actors.begin(), s_Actors.end());

    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted("Character");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(280.f);

    Util::ImGuiUtils::InputWithAutocomplete(
        "##AnimationCharacter",
        m_AnimationActorInput,
        s_Options,
        [](const ActorOption& p_Option) { return p_Option.m_EntityID; },
        [](const ActorOption& p_Option) -> const std::string& {
            return p_Option.m_Label;
        },
        [&](uint64_t p_EntityID, const std::string&, const ActorOption&) {
            m_SelectedAnimationActorID = p_EntityID;
        }
    );

    s_SelectedActor = nullptr;

    for (const auto& s_Option : s_Actors) {
        if (s_Option.m_EntityID == m_SelectedAnimationActorID) {
            s_SelectedActor = &s_Option;
            break;
        }
    }

    const auto s_Player = SDK()->GetLocalPlayer();
    MR::Network* s_Network = s_SelectedActor ?
        s_SelectedActor->m_Actor->m_pMorphemeNetwork->m_pNetwork :
        s_Player && s_Player.m_pInterfaceRef &&
        s_Player.m_pInterfaceRef->m_pMorphemeNetwork ?
        s_Player.m_pInterfaceRef->m_pMorphemeNetwork->m_pNetwork : nullptr;

    auto& s_Log = m_AnimationLogs[m_SelectedAnimationActorID];

    if (ImGui::Checkbox("Record animation changes", &s_Log.m_Enabled) && s_Log.m_Enabled) {
        if (s_Log.m_Records.empty()) {
            s_Log.m_StartedAt = ImGui::GetTime();
        }

        s_Log.m_ActiveRecords.clear();
    }

    ImGui::SameLine();
    const bool s_ClearRecords = ImGui::Button(ICON_MD_DELETE " Clear records");

    AnimationMap s_Animations;
    std::vector<AnimationTraceEvent> s_Trace;

    if (s_Network) {
        std::scoped_lock s_Lock(m_AnimationsMutex);

        if (const auto s_It = m_DisplayedAnimations.find(s_Network);
            s_It != m_DisplayedAnimations.end()) {
            s_Animations = s_It->second;
        }

        if (const auto s_It = m_DisplayedAnimationTrace.find(s_Network);
            s_It != m_DisplayedAnimationTrace.end()) {
            s_Trace = s_It->second;
        }
    }

    auto [s_Contributors, s_Complete] = ComputePoseContributors(std::move(s_Trace));
    const bool s_FreshTrace = s_Complete;

    const double s_Now = ImGui::GetTime();
    constexpr double s_TraceGracePeriod = 0.25;

    if (s_Complete) {
        m_LastCompleteAnimationNetwork = s_Network;
        m_LastCompleteAnimationActorID = m_SelectedAnimationActorID;
        m_LastCompleteAnimations = s_Animations;
        m_LastCompleteContributors = s_Contributors;
        m_LastCompleteAnimationTime = s_Now;
    }
    else if (s_Network && s_Network == m_LastCompleteAnimationNetwork &&
        m_SelectedAnimationActorID == m_LastCompleteAnimationActorID &&
        s_Now - m_LastCompleteAnimationTime <= s_TraceGracePeriod) {
        s_Animations = m_LastCompleteAnimations;
        s_Contributors = m_LastCompleteContributors;
        s_Complete = true;
    }

    struct ResourceRow {
        std::string m_Name;
        std::vector<uint32_t> m_NodeIDs;
        std::string m_NodeIDText;
        double m_Contribution = 0.0;
    };

    std::map<uint64_t, ResourceRow> s_Resources;

    if (s_Complete) {
        for (const auto& [s_NodeID, s_Contribution] : s_Contributors) {
            if (const auto s_It = s_Animations.find(s_NodeID); s_It != s_Animations.end()) {
                auto& s_Row = s_Resources[s_It->second.m_ResourceID.GetID()];
                s_Row.m_Name = s_It->second.m_Name;
                s_Row.m_NodeIDs.push_back(s_NodeID);
                s_Row.m_Contribution += s_Contribution;
            }
        }

        for (auto& [s_Hash, s_Row] : s_Resources) {
            std::sort(s_Row.m_NodeIDs.begin(), s_Row.m_NodeIDs.end());

            for (const uint32_t s_NodeID : s_Row.m_NodeIDs) {
                if (!s_Row.m_NodeIDText.empty()) {
                    s_Row.m_NodeIDText += ", ";
                }

                s_Row.m_NodeIDText += std::to_string(s_NodeID);
            }
        }
    }

    std::map<uint64_t, AnimationRecord> s_CurrentRecords;

    if (s_Complete) {
        for (const auto& [s_Hash, s_Row] : s_Resources) {
            s_CurrentRecords.emplace(s_Hash, AnimationRecord{
                s_Now - s_Log.m_StartedAt, true, s_Row.m_NodeIDText,
                s_Row.m_Name, s_Hash, s_Row.m_Contribution
                });
        }
    }

    if (s_ClearRecords) {
        s_Log.m_Records.clear();
        s_Log.m_StartedAt = s_Now;
        s_Log.m_ActiveRecords = std::move(s_CurrentRecords);
    }

    else if (s_Log.m_Enabled && s_FreshTrace) {
        for (const auto& [s_Hash, s_Previous] : s_Log.m_ActiveRecords) {
            if (!s_CurrentRecords.contains(s_Hash)) {
                AnimationRecord s_Ended = s_Previous;
                s_Ended.m_Time = s_Now - s_Log.m_StartedAt;
                s_Ended.m_Started = false;
                s_Log.m_Records.push_back(std::move(s_Ended));
            }
        }

        for (const auto& [s_Hash, s_Current] : s_CurrentRecords) {
            if (!s_Log.m_ActiveRecords.contains(s_Hash)) {
                s_Log.m_Records.push_back(s_Current);
            }
        }

        s_Log.m_ActiveRecords = std::move(s_CurrentRecords);
    }

    const auto s_DrawHashActions = [&](uint64_t p_Hash, const void* p_RowID) {
        const std::string s_HashText = fmt::format("{:016X}", p_Hash);
        ZString s_ResourceID;
        const bool s_HasPath = SDK()->GetResourceID(ZRuntimeResourceID(p_Hash), s_ResourceID);
        const std::string s_Path = s_HasPath ? s_ResourceID.c_str() : "";

        ImGui::PushID(p_RowID);
        ImGui::TextUnformatted(s_HashText.c_str());

        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("%s", s_HasPath ? s_Path.c_str() : "Animation path unavailable");
        }

        ImGui::SameLine();

        if (ImGui::SmallButton(ICON_MD_CONTENT_COPY "##CopyHash")) {
            CopyToClipboard(s_HashText);
        }

        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("Copy hash");
        }

        ImGui::SameLine();
        ImGui::BeginDisabled(!s_HasPath);

        if (ImGui::SmallButton(ICON_MD_CONTENT_COPY "##CopyPath")) {
            CopyToClipboard(s_Path);
        }

        ImGui::EndDisabled();

        if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) {
            ImGui::SetTooltip("%s", s_HasPath ? "Copy animation path" : "Animation path unavailable");
        }

        ImGui::PopID();
        };

    if (ImGui::BeginTable(
        "##CurrentPlayerAnimationRows",
        4,
        ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg |
        ImGuiTableFlags_Resizable | ImGuiTableFlags_ScrollY,
        ImVec2(0.0f, std::max(120.0f, ImGui::GetContentRegionAvail().y * 0.45f)))) {
        ImGui::TableSetupColumn("Node IDs");
        ImGui::TableSetupColumn("Name");
        ImGui::TableSetupColumn("Animation hash");
        ImGui::TableSetupColumn("Bone contribution");
        ImGui::TableSetupScrollFreeze(0, 1);
        ImGui::TableHeadersRow();

        if (!s_Complete) {
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::TextDisabled("No current animation data");
        }

        for (const auto& [s_Hash, s_Row] : s_Resources) {
            ImGui::TableNextRow();

            ImGui::TableNextColumn();
            ImGui::TextUnformatted(s_Row.m_NodeIDText.c_str());

            ImGui::TableNextColumn();
            ImGui::TextUnformatted(s_Row.m_Name.c_str());

            ImGui::TableNextColumn();
            s_DrawHashActions(s_Hash, &s_Row);

            ImGui::TableNextColumn();
            ImGui::Text("%.6f", s_Row.m_Contribution);
        }

        ImGui::EndTable();
    }

    if (ImGui::CollapsingHeader("Recorded animations", ImGuiTreeNodeFlags_DefaultOpen) &&
        ImGui::BeginTable("##RecordedAnimationRows", 6,
            ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg |
            ImGuiTableFlags_Resizable | ImGuiTableFlags_ScrollY)) {
        ImGui::TableSetupColumn("Time");
        ImGui::TableSetupColumn("Event");
        ImGui::TableSetupColumn("Node IDs");
        ImGui::TableSetupColumn("Name");
        ImGui::TableSetupColumn("Animation hash");
        ImGui::TableSetupColumn("Bone contribution");
        ImGui::TableSetupScrollFreeze(0, 1);
        ImGui::TableHeadersRow();

        ImGuiListClipper s_Clipper;
        s_Clipper.Begin(static_cast<int>(s_Log.m_Records.size()));

        while (s_Clipper.Step()) {
            for (int i = s_Clipper.DisplayStart; i < s_Clipper.DisplayEnd; ++i) {
                const auto& s_Record = s_Log.m_Records[i];
                ImGui::TableNextRow();
                ImGui::TableNextColumn();
                ImGui::Text("%.2f", s_Record.m_Time);
                ImGui::TableNextColumn();
                ImGui::TextUnformatted(s_Record.m_Started ? "Started" : "Ended");
                ImGui::TableNextColumn();
                ImGui::TextUnformatted(s_Record.m_NodeIDs.c_str());
                ImGui::TableNextColumn();
                ImGui::TextUnformatted(s_Record.m_Name.c_str());
                ImGui::TableNextColumn();
                s_DrawHashActions(s_Record.m_Hash, &s_Record);
                ImGui::TableNextColumn();
                ImGui::Text("%.6f", s_Record.m_BoneContribution);
            }
        }

        ImGui::EndTable();
    }

    ImGui::PopFont();
    ImGui::End();
    ImGui::PopFont();
}

namespace {
    std::vector<float> ReadBlendBufferAlphaValues(const NMP::DataBuffer* p_Buffer);
}

DEFINE_PLUGIN_DETOUR(
    DebugMod,
    void,
    ZNodeAnimIOI_TransformTask_sampleAnimSource,
    ZNodeAnimIOI::TransformTask* th,
    MR::Network* network,
    NMP::DataBuffer* outputBuffer
) {
    const uint64_t s_Order = m_AnimationTraceOrder.fetch_add(1, std::memory_order_relaxed);

    p_Hook->CallOriginal(th, network, outputBuffer);

    if (!network || !network->m_networkDefinition || !th) {
        return HookResult<void>(HookAction::Return());
    }

    const uint32_t s_NodeID = th->m_nodeID;
    MR::NetworkDef* s_Def = network->m_networkDefinition;

    if (s_NodeID >= s_Def->m_numNodeDefs || !s_Def->m_nodeDefs || !s_Def->m_nodeDefs[s_NodeID]) {
        return HookResult<void>(HookAction::Return());
    }

    MR::NodeDef* s_NodeDef = s_Def->m_nodeDefs[s_NodeID];
    MR::IAnimSource* s_Source = Functions::ZMorphemeNetworkDef_GetAnimSource->Call(
        s_Def,
        network->m_pVariationInstance,
        s_NodeDef->m_nodeID
    );

    if (s_Source && s_Source->m_pAnimationResource) {
        const auto* s_Resource = static_cast<const ZAnimationResource*>(s_Source->m_pAnimationResource);
        std::scoped_lock s_Lock(m_AnimationsMutex);
        auto& s_Animation = m_CurrentAnimations[network][s_NodeID];
        s_Animation = {
            s_NodeDef->m_pName ? s_NodeDef->m_pName : "", s_Resource->m_ridResource
        };

        AnimationTraceEvent s_Event;
        s_Event.Order = s_Order;
        s_Event.NodeID = s_NodeID;
        s_Event.OutputBuffer = reinterpret_cast<uintptr_t>(outputBuffer);
        s_Event.OutputAlpha = ReadBlendBufferAlphaValues(outputBuffer);
        m_CurrentAnimationTrace[network].push_back(std::move(s_Event));
    }

    return { HookAction::Return() };
}

namespace {
    std::vector<float> ReadBlendBufferAlphaValues(const NMP::DataBuffer* p_Buffer) {
        if (!p_Buffer) {
            return {};
        }

        NMP::DataBuffer s_Buffer{};
        SIZE_T s_Read = 0;

        if (!ReadProcessMemory(GetCurrentProcess(), p_Buffer,
            &s_Buffer, sizeof(s_Buffer), &s_Read) ||
            s_Read != sizeof(s_Buffer) ||
            !s_Buffer.m_length || s_Buffer.m_length > 4096 ||
            !s_Buffer.m_AlphaValues) {
            return {};
        }

        std::vector<float> s_Values(s_Buffer.m_length);
        const SIZE_T s_Size = s_Values.size() * sizeof(float);

        if (!ReadProcessMemory(GetCurrentProcess(), s_Buffer.m_AlphaValues,
            s_Values.data(), s_Size, &s_Read) || s_Read != s_Size) {
            return {};
        }

        if (std::any_of(s_Values.begin(), s_Values.end(),
            [](float p_Value) { return !std::isfinite(p_Value); })) {
            return {};
        }

        return s_Values;
    }
}

DEFINE_PLUGIN_DETOUR(
    DebugMod,
    NMP::DataBuffer*,
    MR_NodeBlendBase_TransformTask_Run,
    MR::NodeBlendBase::TransformTask* th, MR::Network* network
) {
    const uint64_t s_Order = m_AnimationTraceOrder.fetch_add(1, std::memory_order_relaxed);
    AnimationTraceEvent s_Event;
    s_Event.Order = s_Order;
    s_Event.IsBlend = true;

    uint32_t s_NodeID = UINT32_MAX;
    if (th && network) {
        s_NodeID = th->m_nodeID;
        s_Event.Weight = th->m_weighting;

        // Select the effective input order used by the H3 blend task.
        s_Event.InputsSwapped = th->m_blendMode != 0 &&
            th->m_additiveBlendSourceNum == 0;
        const MR::NodeBlendBase* s_BlendNode = th->m_owner;
        SIZE_T s_NodeRead = 0;

        if (!s_BlendNode || !ReadProcessMemory(GetCurrentProcess(),
            &s_BlendNode->m_blendType, &s_Event.Operation,
            sizeof(s_Event.Operation), &s_NodeRead) ||
            s_NodeRead != sizeof(s_Event.Operation)) {
            s_Event.Operation = UINT32_MAX;
        }

        uint32_t s_Count = 0;
        SIZE_T s_Read = 0;

        if (ReadProcessMemory(GetCurrentProcess(), &network->m_transformStackOffset,
            &s_Count, sizeof(s_Count), &s_Read) &&
            s_Read == sizeof(s_Count) && s_Count >= 2 &&
            s_Count <= std::size(network->m_transformStack)) {
            const NMP::DataBuffer* s_Inputs[2]{};
            if (ReadProcessMemory(GetCurrentProcess(),
                &network->m_transformStack[s_Count - 2],
                s_Inputs, sizeof(s_Inputs), &s_Read) &&
                s_Read == sizeof(s_Inputs)) {
                s_Event.FirstBuffer = reinterpret_cast<uintptr_t>(s_Inputs[0]);
                s_Event.SecondBuffer = reinterpret_cast<uintptr_t>(s_Inputs[1]);
                s_Event.FirstAlpha = ReadBlendBufferAlphaValues(s_Inputs[0]);
                s_Event.SecondAlpha = ReadBlendBufferAlphaValues(s_Inputs[1]);
            }
        }
    }

    NMP::DataBuffer* s_Output = p_Hook->CallOriginal(th, network);

    const auto* s_Def = network ? network->m_networkDefinition : nullptr;
    const bool s_HasNode = s_Def && s_Def->m_nodeDefs &&
        s_NodeID < s_Def->m_numNodeDefs && s_Def->m_nodeDefs[s_NodeID] &&
        s_Def->m_nodeDefs[s_NodeID]->m_typeID != 0;

    if (s_HasNode) {
        s_Event.NodeID = s_NodeID;
        s_Event.OutputBuffer = reinterpret_cast<uintptr_t>(s_Output);
        s_Event.OutputAlpha = ReadBlendBufferAlphaValues(s_Output);

        std::scoped_lock s_Lock(m_AnimationsMutex);
        m_CurrentAnimationTrace[network].push_back(std::move(s_Event));
    }

    return { HookAction::Return(), s_Output };
}

DEFINE_PLUGIN_DETOUR(DebugMod, void, ZMorphemeNetworkInstance_UpdateNetworkFull,
    ZMorphemeNetworkInstance* th, float fDeltaTime, bool bIsOnMainThread, bool bPrintDebug) {
    MR::Network* s_Network = th ? th->m_pNetwork : nullptr;

    if (s_Network) {
        std::scoped_lock s_Lock(m_AnimationsMutex);
        m_CurrentAnimations[s_Network].clear();
        m_CurrentAnimationTrace[s_Network].clear();
    }

    p_Hook->CallOriginal(th, fDeltaTime, bIsOnMainThread, bPrintDebug);

    if (s_Network) {
        std::scoped_lock s_Lock(m_AnimationsMutex);
        m_DisplayedAnimations[s_Network] = std::move(m_CurrentAnimations[s_Network]);
        m_CurrentAnimations.erase(s_Network);
        m_DisplayedAnimationTrace[s_Network] = std::move(m_CurrentAnimationTrace[s_Network]);
        m_CurrentAnimationTrace.erase(s_Network);
    }

    return { HookAction::Return() };
}
