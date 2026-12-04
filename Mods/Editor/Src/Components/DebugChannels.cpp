#include "Editor.h"

#include <queue>
#include <unordered_set>

#include "Glacier/ZModule.h"
#include "Glacier/Enums.h"
#include "Glacier/SColorRGB.h"
#include "Glacier/ZColor.h"

#include "Logging.h"

#include <SimpleMath.h>

static constexpr uint32_t c_MoveToTransformId = Hash::Crc32("m_rMoveToTransform");

class ZGuideLadder;
class ZGuideWindow;
class ZPFBoxEntity;
class ZPFObstacleEntity;
class ZPFSeedPoint;
class ZDebugGizmoEntity;
class ZPureWaveModifierEntity;
class ZLightEntity;
class ZDarkLightEntity;
class ZBoxReflectionEntity;
class ZCubemapProbeEntity;
class ZVolumeLightEntity;
class ZParticleEmitterBoxEntity;
class ZParticleEmitterEmitterEntity;
class ZParticleEmitterMeshEntity;
class ZParticleEmitterPointEntity;
class ZParticleGlobalAttractorEntity;
class ZParticleKillVolumeEntity;
class ZGateEntity;
class ZOccluderEntity;
class ZDecalsSpawnEntity;
class ZStaticDecalEntity;
class ZLiquidTrailEntity;
class ZCrowdActorGroupEntity;
class ZCrowdActorGroupFocalPointEntity;
class ZCrowdEntity;
class ZManualActorEntity;
class ZSplineCrowdFlowEntity;
class ZBoxShapeAspect;
class ZCapsuleShapeAspect;
class ZSphereShapeAspect;
class ZWindEntity;
class ZAISoundConnector;
class ZAISoundConnectorTarget;
class ZAISoundModifierVolume;
class ZAIVisionBlockerPlane;
class ZAgitatedGuardPointEntity;
class ZAgitatedWaypointEntity;
class ZCombatActEntity;
class ZLookAtEntity;
class ZOutfitProviderEntity;
class ZPointOfInterestEntity;
class ZActBehaviorEntity;
class ZSpawnPointEntity;
class ZBystanderPointEntity;
class ZWaypointEntity;
class ZPatrolBehaviorEntity;
class ZPostfilterAreaBoxEntity;
class ZFogBoxEntity;
class ZBoxVolumeEntity;
class ZSphereVolumeEntity;
class ZVolumeShapeEntity;
class ZCameraEntity;
class ZOrientationEntity;
class ZScatterContainerEntity;
class ZTrailShapeEntity;
class ZSplineEntity;
class ZSplineControlPointEntity;
class ZAudioEmitterSpatialAspect;
class ZAudioEmitterVolumetricAspect;
class ZClothWireEntity;
class ZChildNetworkActEntity;
class ZCompositeEntity;

void Editor::InitializeDebugChannels() {
    m_DebugChannels.push_back(std::make_pair("Guides - cover", DEBUGCHANNEL_GUIDES_COVER));
    m_DebugChannels.push_back(std::make_pair("Guides - ladders", DEBUGCHANNEL_GUIDES_LADDERS));
    m_DebugChannels.push_back(std::make_pair("Guides - windows", DEBUGCHANNEL_GUIDES_WINDOWS));
    m_DebugChannels.push_back(std::make_pair("Guides - pathfinder", DEBUGCHANNEL_GUIDES_PATHFINDER));
    m_DebugChannels.push_back(std::make_pair("Default", DEBUGCHANNEL_DEFAULT));
    m_DebugChannels.push_back(std::make_pair("Light", DEBUGCHANNEL_LIGHT));
    m_DebugChannels.push_back(std::make_pair("Particles", DEBUGCHANNEL_PARTICLES));
    m_DebugChannels.push_back(std::make_pair("Partitioning", DEBUGCHANNEL_PARTITIONING));
    m_DebugChannels.push_back(std::make_pair("Decals", DEBUGCHANNEL_DECALS));
    m_DebugChannels.push_back(std::make_pair("Crowd", DEBUGCHANNEL_CROWD));
    m_DebugChannels.push_back(std::make_pair("Physics", DEBUGCHANNEL_PHYSICS));
    m_DebugChannels.push_back(std::make_pair("Hero", DEBUGCHANNEL_HERO));
    m_DebugChannels.push_back(std::make_pair("AI", DEBUGCHANNEL_AI));
    m_DebugChannels.push_back(std::make_pair("AI situation", DEBUGCHANNEL_AI_SITUATION));
    m_DebugChannels.push_back(std::make_pair("AI area", DEBUGCHANNEL_AI_AREA));
    m_DebugChannels.push_back(std::make_pair("NPC locomotion", DEBUGCHANNEL_NPC_LOCOMOTION));
    m_DebugChannels.push_back(std::make_pair("Game", DEBUGCHANNEL_GAME));
    m_DebugChannels.push_back(std::make_pair("Alignment", DEBUGCHANNEL_ALIGNMENT));
    m_DebugChannels.push_back(std::make_pair("Engine", DEBUGCHANNEL_ENGINE));
    m_DebugChannels.push_back(std::make_pair("Sound", DEBUGCHANNEL_SOUND));
    m_DebugChannels.push_back(std::make_pair("Animation", DEBUGCHANNEL_ANIMATION));
    m_DebugChannels.push_back(std::make_pair("Cloth", DEBUGCHANNEL_CLOTH));
    m_DebugChannels.push_back(std::make_pair("Sound partitioning", DEBUGCHANNEL_SOUND_PARTITIONING));
    m_DebugChannels.push_back(std::make_pair("UI", DEBUGCHANNEL_UI));

    m_DebugChannelNameToTypeNames["Guides - cover"].push_back("ZCoverPlane");

    m_DebugChannelNameToTypeNames["Guides - ladders"].push_back("ZGuideLadder");

    m_DebugChannelNameToTypeNames["Guides - windows"].push_back("ZGuideWindow");

    m_DebugChannelNameToTypeNames["Guides - pathfinder"].push_back("ZPFBoxEntity");
    m_DebugChannelNameToTypeNames["Guides - pathfinder"].push_back("ZPFObstacleEntity");
    m_DebugChannelNameToTypeNames["Guides - pathfinder"].push_back("ZPFSeedPoint");

    m_DebugChannelNameToTypeNames["Default"].push_back("ZDebugGizmoEntity");
    m_DebugChannelNameToTypeNames["Default"].push_back("ZPureWaveModifierEntity");

    m_DebugChannelNameToTypeNames["Light"].push_back("ZDebugGizmoEntity");
    m_DebugChannelNameToTypeNames["Light"].push_back("ZLightEntity");
    m_DebugChannelNameToTypeNames["Light"].push_back("ZDarkLightEntity");
    m_DebugChannelNameToTypeNames["Light"].push_back("ZBoxReflectionEntity");
    m_DebugChannelNameToTypeNames["Light"].push_back("ZCubemapProbeEntity");
    m_DebugChannelNameToTypeNames["Light"].push_back("ZVolumeLightEntity");

    m_DebugChannelNameToTypeNames["Particles"].push_back("ZDebugGizmoEntity");
    m_DebugChannelNameToTypeNames["Particles"].push_back("ZParticleEmitterBoxEntity");
    m_DebugChannelNameToTypeNames["Particles"].push_back("ZParticleEmitterEmitterEntity");
    m_DebugChannelNameToTypeNames["Particles"].push_back("ZParticleEmitterMeshEntity");
    m_DebugChannelNameToTypeNames["Particles"].push_back("ZParticleEmitterPointEntity");
    m_DebugChannelNameToTypeNames["Particles"].push_back("ZParticleGlobalAttractorEntity");
    m_DebugChannelNameToTypeNames["Particles"].push_back("ZParticleKillVolumeEntity");

    m_DebugChannelNameToTypeNames["Partitioning"].push_back("ZDebugGizmoEntity");
    m_DebugChannelNameToTypeNames["Partitioning"].push_back("ZGateEntity");
    m_DebugChannelNameToTypeNames["Partitioning"].push_back("ZOccluderEntity");

    m_DebugChannelNameToTypeNames["Decals"].push_back("ZDebugGizmoEntity");
    m_DebugChannelNameToTypeNames["Decals"].push_back("ZDecalsSpawnEntity");
    m_DebugChannelNameToTypeNames["Decals"].push_back("ZStaticDecalEntity");
    m_DebugChannelNameToTypeNames["Decals"].push_back("ZLiquidTrailEntity");

    m_DebugChannelNameToTypeNames["Crowd"].push_back("ZDebugGizmoEntity");
    m_DebugChannelNameToTypeNames["Crowd"].push_back("ZCrowdActorGroupEntity");
    m_DebugChannelNameToTypeNames["Crowd"].push_back("ZCrowdActorGroupFocalPointEntity");
    m_DebugChannelNameToTypeNames["Crowd"].push_back("ZCrowdEntity");
    m_DebugChannelNameToTypeNames["Crowd"].push_back("ZManualActorEntity");
    m_DebugChannelNameToTypeNames["Crowd"].push_back("ZSplineCrowdFlowEntity");

    m_DebugChannelNameToTypeNames["Physics"].push_back("ZDebugGizmoEntity");
    m_DebugChannelNameToTypeNames["Physics"].push_back("ZBoxShapeAspect");
    m_DebugChannelNameToTypeNames["Physics"].push_back("ZCapsuleShapeAspect");
    m_DebugChannelNameToTypeNames["Physics"].push_back("ZSphereShapeAspect");
    m_DebugChannelNameToTypeNames["Physics"].push_back("ZWindEntity");

    m_DebugChannelNameToTypeNames["Hero"].push_back("ZDebugGizmoEntity");

    m_DebugChannelNameToTypeNames["AI"].push_back("ZDebugGizmoEntity");
    m_DebugChannelNameToTypeNames["AI"].push_back("ZAISoundConnector");
    m_DebugChannelNameToTypeNames["AI"].push_back("ZAISoundConnectorTarget");
    m_DebugChannelNameToTypeNames["AI"].push_back("ZAISoundModifierVolume");
    m_DebugChannelNameToTypeNames["AI"].push_back("ZAIVisionBlockerPlane");
    m_DebugChannelNameToTypeNames["AI"].push_back("ZAgitatedGuardPointEntity");
    m_DebugChannelNameToTypeNames["AI"].push_back("ZAgitatedWaypointEntity");
    m_DebugChannelNameToTypeNames["AI"].push_back("ZCombatActEntity");
    m_DebugChannelNameToTypeNames["AI"].push_back("ZLookAtEntity");
    m_DebugChannelNameToTypeNames["AI"].push_back("ZOutfitProviderEntity");
    m_DebugChannelNameToTypeNames["AI"].push_back("ZPointOfInterestEntity");
    m_DebugChannelNameToTypeNames["AI"].push_back("ZActBehaviorEntity");
    m_DebugChannelNameToTypeNames["AI"].push_back("ZSpawnPointEntity");
    m_DebugChannelNameToTypeNames["AI"].push_back("ZBystanderPointEntity");
    m_DebugChannelNameToTypeNames["AI"].push_back("ZWaypointEntity");
    m_DebugChannelNameToTypeNames["AI"].push_back("ZPatrolBehaviorEntity");

    m_DebugChannelNameToTypeNames["AI situation"].push_back("ZDebugGizmoEntity");

    m_DebugChannelNameToTypeNames["AI area"].push_back("ZDebugGizmoEntity");

    m_DebugChannelNameToTypeNames["Game"].push_back("ZDebugGizmoEntity");
    m_DebugChannelNameToTypeNames["Game"].push_back("ZPostfilterAreaBoxEntity");
    m_DebugChannelNameToTypeNames["Game"].push_back("ZFogBoxEntity");

    m_DebugChannelNameToTypeNames["Alignment"].push_back("ZDebugGizmoEntity");

    m_DebugChannelNameToTypeNames["Engine"].push_back("ZDebugGizmoEntity");
    m_DebugChannelNameToTypeNames["Engine"].push_back("ZBoxVolumeEntity");
    m_DebugChannelNameToTypeNames["Engine"].push_back("ZSphereVolumeEntity");
    m_DebugChannelNameToTypeNames["Engine"].push_back("ZVolumeShapeEntity");
    m_DebugChannelNameToTypeNames["Engine"].push_back("ZCameraEntity");
    m_DebugChannelNameToTypeNames["Engine"].push_back("ZOrientationEntity");
    m_DebugChannelNameToTypeNames["Engine"].push_back("ZScatterContainerEntity");
    m_DebugChannelNameToTypeNames["Engine"].push_back("ZTrailShapeEntity");
    m_DebugChannelNameToTypeNames["Engine"].push_back("ZSplineEntity");
    m_DebugChannelNameToTypeNames["Engine"].push_back("ZSplineControlPointEntity");
    m_DebugChannelNameToTypeNames["Engine"].push_back("ZSequenceEntity");

    m_DebugChannelNameToTypeNames["Sound"].push_back("ZDebugGizmoEntity");
    m_DebugChannelNameToTypeNames["Sound"].push_back("ZAudioEmitterSpatialAspect");
    m_DebugChannelNameToTypeNames["Sound"].push_back("ZAudioEmitterVolumetricAspect");
    m_DebugChannelNameToTypeNames["Sound"].push_back("ZSoundGateEntity");

    m_DebugChannelNameToTypeNames["Animation"].push_back("ZDebugGizmoEntity");

    m_DebugChannelNameToTypeNames["Cloth"].push_back("ZDebugGizmoEntity");
    m_DebugChannelNameToTypeNames["Cloth"].push_back("ZClothWireEntity");

    m_DebugChannelNameToTypeNames["Sound partitioning"].push_back("ZDebugGizmoEntity");

    m_DebugChannelNameToTypeNames["UI"].push_back("ZDebugGizmoEntity");

    for (const auto& [s_DebugChannelName, s_DebugChannel] : m_DebugChannels) {
        for (const auto& s_TypeName : m_DebugChannelNameToTypeNames[s_DebugChannelName]) {
            m_DebugChannelToTypeNameToGizmoState[s_DebugChannel][s_TypeName] = true;
            m_DebugChannelToTypeNameToShapeState[s_DebugChannel][s_TypeName] = true;
        }
    }
}

void Editor::InitializeDebugEntityTypeIDs() {
    ZTypeRegistry* s_TypeRegistry = (*Globals::TypeRegistry);

    m_DebugEntityTypeIds.resize(DebugEntityTypeName::Count);

    m_DebugEntityTypeIds[DebugEntityTypeName::CoverPlane] = s_TypeRegistry->GetTypeID("ZCoverPlane");
    m_DebugEntityTypeIds[DebugEntityTypeName::GuideLadder] = s_TypeRegistry->GetTypeID("ZGuideLadder");
    m_DebugEntityTypeIds[DebugEntityTypeName::GuideWindow] = s_TypeRegistry->GetTypeID("ZGuideWindow");
    m_DebugEntityTypeIds[DebugEntityTypeName::PFBoxEntity] = s_TypeRegistry->GetTypeID("ZPFBoxEntity");
    m_DebugEntityTypeIds[DebugEntityTypeName::PFObstacleEntity] = s_TypeRegistry->GetTypeID("ZPFObstacleEntity");
    m_DebugEntityTypeIds[DebugEntityTypeName::PFSeedPoint] = s_TypeRegistry->GetTypeID("ZPFSeedPoint");
    m_DebugEntityTypeIds[DebugEntityTypeName::DebugGizmoEntity] = s_TypeRegistry->GetTypeID("ZDebugGizmoEntity");
    m_DebugEntityTypeIds[DebugEntityTypeName::PureWaveModifierEntity] = s_TypeRegistry->GetTypeID("ZPureWaveModifierEntity");
    m_DebugEntityTypeIds[DebugEntityTypeName::LightEntity] = s_TypeRegistry->GetTypeID("ZLightEntity");
    m_DebugEntityTypeIds[DebugEntityTypeName::DarkLightEntity] = s_TypeRegistry->GetTypeID("ZDarkLightEntity");
    m_DebugEntityTypeIds[DebugEntityTypeName::BoxReflectionEntity] = s_TypeRegistry->GetTypeID("ZBoxReflectionEntity");
    m_DebugEntityTypeIds[DebugEntityTypeName::CubemapProbeEntity] = s_TypeRegistry->GetTypeID("ZCubemapProbeEntity");
    m_DebugEntityTypeIds[DebugEntityTypeName::VolumeLightEntity] = s_TypeRegistry->GetTypeID("ZVolumeLightEntity");
    m_DebugEntityTypeIds[DebugEntityTypeName::ParticleEmitterBoxEntity] = s_TypeRegistry->GetTypeID("ZParticleEmitterBoxEntity");
    m_DebugEntityTypeIds[DebugEntityTypeName::ParticleEmitterEmitterEntity] = s_TypeRegistry->GetTypeID("ZParticleEmitterEmitterEntity");
    m_DebugEntityTypeIds[DebugEntityTypeName::ParticleEmitterMeshEntity] = s_TypeRegistry->GetTypeID("ZParticleEmitterMeshEntity");
    m_DebugEntityTypeIds[DebugEntityTypeName::ParticleEmitterPointEntity] = s_TypeRegistry->GetTypeID("ZParticleEmitterPointEntity");
    m_DebugEntityTypeIds[DebugEntityTypeName::ParticleGlobalAttractorEntity] = s_TypeRegistry->GetTypeID("ZParticleGlobalAttractorEntity");
    m_DebugEntityTypeIds[DebugEntityTypeName::ParticleKillVolumeEntity] = s_TypeRegistry->GetTypeID("ZParticleKillVolumeEntity");
    m_DebugEntityTypeIds[DebugEntityTypeName::GateEntity] = s_TypeRegistry->GetTypeID("ZGateEntity");
    m_DebugEntityTypeIds[DebugEntityTypeName::OccluderEntity] = s_TypeRegistry->GetTypeID("ZOccluderEntity");
    m_DebugEntityTypeIds[DebugEntityTypeName::DecalsSpawnEntity] = s_TypeRegistry->GetTypeID("ZDecalsSpawnEntity");
    m_DebugEntityTypeIds[DebugEntityTypeName::StaticDecalEntity] = s_TypeRegistry->GetTypeID("ZStaticDecalEntity");
    m_DebugEntityTypeIds[DebugEntityTypeName::LiquidTrailEntity] = s_TypeRegistry->GetTypeID("ZLiquidTrailEntity");
    m_DebugEntityTypeIds[DebugEntityTypeName::CrowdActorGroupEntity] = s_TypeRegistry->GetTypeID("ZCrowdActorGroupEntity");
    m_DebugEntityTypeIds[DebugEntityTypeName::CrowdActorGroupFocalPointEntity] = s_TypeRegistry->GetTypeID("ZCrowdActorGroupFocalPointEntity");
    m_DebugEntityTypeIds[DebugEntityTypeName::CrowdEntity] = s_TypeRegistry->GetTypeID("ZCrowdEntity");
    m_DebugEntityTypeIds[DebugEntityTypeName::ManualActorEntity] = s_TypeRegistry->GetTypeID("ZManualActorEntity");
    m_DebugEntityTypeIds[DebugEntityTypeName::SplineCrowdFlowEntity] = s_TypeRegistry->GetTypeID("ZSplineCrowdFlowEntity");
    m_DebugEntityTypeIds[DebugEntityTypeName::BoxShapeAspect] = s_TypeRegistry->GetTypeID("ZBoxShapeAspect");
    m_DebugEntityTypeIds[DebugEntityTypeName::CapsuleShapeAspect] = s_TypeRegistry->GetTypeID("ZCapsuleShapeAspect");
    m_DebugEntityTypeIds[DebugEntityTypeName::SphereShapeAspect] = s_TypeRegistry->GetTypeID("ZSphereShapeAspect");
    m_DebugEntityTypeIds[DebugEntityTypeName::WindEntity] = s_TypeRegistry->GetTypeID("ZWindEntity");
    m_DebugEntityTypeIds[DebugEntityTypeName::AISoundConnector] = s_TypeRegistry->GetTypeID("ZAISoundConnector");
    m_DebugEntityTypeIds[DebugEntityTypeName::AISoundConnectorTarget] = s_TypeRegistry->GetTypeID("ZAISoundConnectorTarget");
    m_DebugEntityTypeIds[DebugEntityTypeName::AISoundModifierVolume] = s_TypeRegistry->GetTypeID("ZAISoundModifierVolume");
    m_DebugEntityTypeIds[DebugEntityTypeName::AIVisionBlockerPlane] = s_TypeRegistry->GetTypeID("ZAIVisionBlockerPlane");
    m_DebugEntityTypeIds[DebugEntityTypeName::AgitatedGuardPointEntity] = s_TypeRegistry->GetTypeID("ZAgitatedGuardPointEntity");
    m_DebugEntityTypeIds[DebugEntityTypeName::AgitatedWaypointEntity] = s_TypeRegistry->GetTypeID("ZAgitatedWaypointEntity");
    m_DebugEntityTypeIds[DebugEntityTypeName::CombatActEntity] = s_TypeRegistry->GetTypeID("ZCombatActEntity");
    m_DebugEntityTypeIds[DebugEntityTypeName::LookAtEntity] = s_TypeRegistry->GetTypeID("ZLookAtEntity");
    m_DebugEntityTypeIds[DebugEntityTypeName::OutfitProviderEntity] = s_TypeRegistry->GetTypeID("ZOutfitProviderEntity");
    m_DebugEntityTypeIds[DebugEntityTypeName::PointOfInterestEntity] = s_TypeRegistry->GetTypeID("ZPointOfInterestEntity");
    m_DebugEntityTypeIds[DebugEntityTypeName::ActBehaviorEntity] = s_TypeRegistry->GetTypeID("ZActBehaviorEntity");
    m_DebugEntityTypeIds[DebugEntityTypeName::SpawnPointEntity] = s_TypeRegistry->GetTypeID("ZSpawnPointEntity");
    m_DebugEntityTypeIds[DebugEntityTypeName::BystanderPointEntity] = s_TypeRegistry->GetTypeID("ZBystanderPointEntity");
    m_DebugEntityTypeIds[DebugEntityTypeName::WaypointEntity] = s_TypeRegistry->GetTypeID("ZWaypointEntity");
    m_DebugEntityTypeIds[DebugEntityTypeName::PatrolBehaviorEntity] = s_TypeRegistry->GetTypeID("ZPatrolBehaviorEntity");
    m_DebugEntityTypeIds[DebugEntityTypeName::PostfilterAreaBoxEntity] = s_TypeRegistry->GetTypeID("ZPostfilterAreaBoxEntity");
    m_DebugEntityTypeIds[DebugEntityTypeName::FogBoxEntity] = s_TypeRegistry->GetTypeID("ZFogBoxEntity");
    m_DebugEntityTypeIds[DebugEntityTypeName::BoxVolumeEntity] = s_TypeRegistry->GetTypeID("ZBoxVolumeEntity");
    m_DebugEntityTypeIds[DebugEntityTypeName::SphereVolumeEntity] = s_TypeRegistry->GetTypeID("ZSphereVolumeEntity");
    m_DebugEntityTypeIds[DebugEntityTypeName::VolumeShapeEntity] = s_TypeRegistry->GetTypeID("ZVolumeShapeEntity");
    m_DebugEntityTypeIds[DebugEntityTypeName::CameraEntity] = s_TypeRegistry->GetTypeID("ZCameraEntity");
    m_DebugEntityTypeIds[DebugEntityTypeName::OrientationEntity] = s_TypeRegistry->GetTypeID("ZOrientationEntity");
    m_DebugEntityTypeIds[DebugEntityTypeName::ScatterContainerEntity] = s_TypeRegistry->GetTypeID("ZScatterContainerEntity");
    m_DebugEntityTypeIds[DebugEntityTypeName::TrailShapeEntity] = s_TypeRegistry->GetTypeID("ZTrailShapeEntity");
    m_DebugEntityTypeIds[DebugEntityTypeName::SplineEntity] = s_TypeRegistry->GetTypeID("ZSplineEntity");
    m_DebugEntityTypeIds[DebugEntityTypeName::SplineControlPointEntity] = s_TypeRegistry->GetTypeID("ZSplineControlPointEntity");
    m_DebugEntityTypeIds[DebugEntityTypeName::AudioEmitterSpatialAspect] = s_TypeRegistry->GetTypeID("ZAudioEmitterSpatialAspect");
    m_DebugEntityTypeIds[DebugEntityTypeName::AudioEmitterVolumetricAspect] = s_TypeRegistry->GetTypeID("ZAudioEmitterVolumetricAspect");
    m_DebugEntityTypeIds[DebugEntityTypeName::ClothWireEntity] = s_TypeRegistry->GetTypeID("ZClothWireEntity");
    m_DebugEntityTypeIds[DebugEntityTypeName::SoundGateEntity] = s_TypeRegistry->GetTypeID("ZSoundGateEntity");
    m_DebugEntityTypeIds[DebugEntityTypeName::SequenceEntity] = s_TypeRegistry->GetTypeID("ZSequenceEntity");
}

void Editor::DrawDebugChannelsWindow(bool p_HasFocus) {
    if (!p_HasFocus || !m_ShowDebugChannelsWindow) {
        return;
    }

    ImGui::PushFont(SDK()->GetImGuiBlackFont(), 0.f);
    const auto s_IsWindowExpanded = ImGui::Begin("Debug channels", &m_ShowDebugChannelsWindow);
    ImGui::PushFont(SDK()->GetImGuiRegularFont(), 0.f);

    if (s_IsWindowExpanded) {
        if (m_DebugChannels.empty()) {
            InitializeDebugChannels();
            InitializeDebugEntityTypeIDs();
        }

        size_t s_DebugEntityCount;

        {
            std::scoped_lock s_Lock(m_DebugEntitiesMutex);
            s_DebugEntityCount = m_EntityRefToDebugEntities.size();
        }

        if (s_DebugEntityCount) {
            ImGui::Text("Debug entity count: %zu", s_DebugEntityCount);

            ImGui::Separator();

            ImGui::Checkbox("Draw gizmos", &m_DrawGizmos);

            ImGui::Indent();
            ImGui::BeginDisabled(!m_DrawGizmos);

            if (ImGui::RadioButton(
                "Channels/types##Gizmos",
                m_GizmoDrawMode == DebugDrawMode::SelectedChannelsAndTypes
            )) {
                m_GizmoDrawMode = DebugDrawMode::SelectedChannelsAndTypes;
            }

            if (ImGui::RadioButton(
                "Selected entity##Gizmos",
                m_GizmoDrawMode == DebugDrawMode::SelectedEntity
            )) {
                m_GizmoDrawMode = DebugDrawMode::SelectedEntity;
            }

            if (ImGui::RadioButton(
                "All##Gizmos",
                m_GizmoDrawMode == DebugDrawMode::All
            )) {
                m_GizmoDrawMode = DebugDrawMode::All;
            }

            ImGui::EndDisabled();
            ImGui::Unindent();

            ImGui::Separator();

            ImGui::Checkbox("Draw shapes", &m_DrawShapes);

            ImGui::Indent();
            ImGui::BeginDisabled(!m_DrawShapes);

            if (ImGui::RadioButton(
                "Channels/types##Shapes",
                m_ShapeDrawMode == DebugDrawMode::SelectedChannelsAndTypes
            )) {
                m_ShapeDrawMode = DebugDrawMode::SelectedChannelsAndTypes;
            }

            if (ImGui::RadioButton(
                "Selected entity##Shapes",
                m_ShapeDrawMode == DebugDrawMode::SelectedEntity
            )) {
                m_ShapeDrawMode = DebugDrawMode::SelectedEntity;
            }

            ImGui::EndDisabled();
            ImGui::Unindent();

            ImGui::Separator();

            ImGui::BeginDisabled(!m_DrawGizmos && !m_DrawShapes);
            ImGui::Checkbox("Draw entity IDs", &m_DrawEntityIDs);
            ImGui::EndDisabled();

            const bool s_UseChannelAndTypeNameFilters =
                (m_DrawGizmos &&
                    m_GizmoDrawMode == DebugDrawMode::SelectedChannelsAndTypes) ||
                (m_DrawShapes &&
                    m_ShapeDrawMode == DebugDrawMode::SelectedChannelsAndTypes);

            ImGui::BeginDisabled(!s_UseChannelAndTypeNameFilters);

            for (const auto& s_Pair : m_DebugChannels) {
                const std::string s_Header = fmt::format(
                    "{} ({})",
                    s_Pair.first,
                    m_DebugChannelToDebugEntityCount[s_Pair.second]
                );

                if (ImGui::CollapsingHeader(s_Header.c_str())) {
                    bool& s_DrawGizmos = m_DebugChannelToGizmoState[s_Pair.second];
                    bool& s_DrawShapes = m_DebugChannelToShapeState[s_Pair.second];

                    ImGui::Checkbox(fmt::format("Draw gizmos##{}", s_Pair.first).c_str(), &s_DrawGizmos);
                    ImGui::Checkbox(fmt::format("Draw shapes##{}", s_Pair.first).c_str(), &s_DrawShapes);

                    ImGui::Separator();

                    const auto& s_TypeNameToDebugEntityCount =
                        m_DebugChannelToTypeNameToDebugEntityCount[s_Pair.second];

                    auto& s_TypeNameToGizmoState =
                        m_DebugChannelToTypeNameToGizmoState[s_Pair.second];

                    auto& s_TypeNameToShapeState =
                        m_DebugChannelToTypeNameToShapeState[s_Pair.second];

                    if (ImGui::BeginTable("DebugEntityTypes", 3)) {
                        const auto s_CenterItem = [](float p_ItemWidth) {
                            const float s_AvailableWidth = ImGui::GetContentRegionAvail().x;

                            ImGui::SetCursorPosX(
                                ImGui::GetCursorPosX() + (s_AvailableWidth - p_ItemWidth) * 0.5f
                            );
                            };

                        ImGui::TableSetupColumn("Type", ImGuiTableColumnFlags_WidthFixed, 500.f);
                        ImGui::TableSetupColumn(
                            "Gizmo",
                            ImGuiTableColumnFlags_WidthFixed,
                            ImGui::CalcTextSize("Gizmo").x + ImGui::GetStyle().CellPadding.x * 2.f
                        );
                        ImGui::TableSetupColumn(
                            "Shape",
                            ImGuiTableColumnFlags_WidthFixed,
                            ImGui::CalcTextSize("Shape").x + ImGui::GetStyle().CellPadding.x * 2.f
                        );

                        ImGui::TableNextRow(ImGuiTableRowFlags_Headers);

                        ImGui::TableNextColumn();
                        s_CenterItem(ImGui::CalcTextSize("Type").x);
                        ImGui::TextUnformatted("Type");

                        ImGui::TableNextColumn();
                        s_CenterItem(ImGui::CalcTextSize("Gizmo").x);
                        ImGui::TextUnformatted("Gizmo");

                        ImGui::TableNextColumn();
                        s_CenterItem(ImGui::CalcTextSize("Shape").x);
                        ImGui::TextUnformatted("Shape");

                        for (const auto& [s_TypeName, s_Count] : s_TypeNameToDebugEntityCount) {
                            bool& s_DrawGizmo = s_TypeNameToGizmoState[s_TypeName];
                            bool& s_DrawShape = s_TypeNameToShapeState[s_TypeName];

                            ImGui::TableNextRow();

                            ImGui::TableNextColumn();
                            ImGui::AlignTextToFramePadding();
                            ImGui::Text("%s (%u)", s_TypeName.c_str(), s_Count);

                            ImGui::TableNextColumn();
                            ImGui::BeginDisabled(!s_DrawGizmos);
                            s_CenterItem(ImGui::GetFrameHeight());
                            ImGui::Checkbox(
                                fmt::format("##Gizmo{}{}", s_Pair.first, s_TypeName).c_str(),
                                &s_DrawGizmo
                            );
                            ImGui::EndDisabled();

                            ImGui::TableNextColumn();
                            ImGui::BeginDisabled(!s_DrawShapes);
                            s_CenterItem(ImGui::GetFrameHeight());
                            ImGui::Checkbox(
                                fmt::format("##Shape{}{}", s_Pair.first, s_TypeName).c_str(),
                                &s_DrawShape
                            );
                            ImGui::EndDisabled();

                            DrawShapeOptions(s_TypeName, !s_DrawShapes || !s_DrawShape);
                        }

                        ImGui::EndTable();
                    }
                }
            }

            ImGui::EndDisabled();
        }
        else {
            if (ImGui::Button("Get debug entities")) {
                QueueTask([this] {
                    if (!m_CachedEntityTree || !m_CachedEntityTree->Entity) {
                        UpdateEntities();
                    }

                    GetDebugEntities(m_CachedEntityTree);
                });
            }
        }
    }

    ImGui::PopFont();
    ImGui::End();
    ImGui::PopFont();
}

template <typename F>
void Editor::ForEachDrawnDebugEntity(const bool p_Gizmos, const F& p_Callback) {
    const DebugDrawMode s_DrawMode = p_Gizmos ? m_GizmoDrawMode : m_ShapeDrawMode;

    if (s_DrawMode == DebugDrawMode::SelectedEntity) {
        const auto s_Iterator = m_EntityRefToDebugEntities.find(m_SelectedEntity);

        if (s_Iterator == m_EntityRefToDebugEntities.end()) {
            return;
        }

        for (const auto& s_DebugEntity : s_Iterator->second) {
            if (s_DebugEntity->m_HasGizmo == p_Gizmos) {
                p_Callback(*s_DebugEntity);
            }
        }

        return;
    }

    auto& s_Groups = p_Gizmos ? m_DebugChannelToTypeNameToGizmoEntities : m_DebugChannelToTypeNameToShapeEntities;
    auto& s_ChannelStates = p_Gizmos ? m_DebugChannelToGizmoState : m_DebugChannelToShapeState;
    auto& s_TypeNameStates = p_Gizmos ? m_DebugChannelToTypeNameToGizmoState : m_DebugChannelToTypeNameToShapeState;
    const bool s_UseFilters = s_DrawMode == DebugDrawMode::SelectedChannelsAndTypes;

    for (const auto& [s_DebugChannel, s_TypeNameToDebugEntities] : s_Groups) {
        if (s_UseFilters && !s_ChannelStates[s_DebugChannel]) {
            continue;
        }

        auto& s_ChannelTypeNameStates = s_TypeNameStates[s_DebugChannel];

        for (const auto& [s_TypeName, s_DebugEntities] : s_TypeNameToDebugEntities) {
            if (s_UseFilters && !s_ChannelTypeNameStates[s_TypeName]) {
                continue;
            }

            for (DebugEntity* s_DebugEntity : s_DebugEntities) {
                p_Callback(*s_DebugEntity);
            }
        }
    }
}

void Editor::DrawDebugEntities(IRenderer* p_Renderer) {
    if (!m_DrawGizmos && !m_DrawShapes) {
        return;
    }

    std::scoped_lock s_Lock(m_DebugEntitiesMutex);

    p_Renderer->SetDistanceCullingEnabled(true);

    // An entity can have several debug entities, but its ID is drawn once.
    std::unordered_set<ZSpatialEntity*> s_EntitiesToDrawIDFor;

    if (m_DrawGizmos) {
        ForEachDrawnDebugEntity(true, [&](DebugEntity& p_DebugEntity) {
            auto& s_GizmoEntity = static_cast<GizmoEntity&>(p_DebugEntity);

            if (DrawGizmo(s_GizmoEntity, p_Renderer) && m_DrawEntityIDs) {
                s_EntitiesToDrawIDFor.insert(s_GizmoEntity.m_SpatialEntity);
            }
        });
    }

    if (m_DrawShapes) {
        ForEachDrawnDebugEntity(false, [&](DebugEntity& p_DebugEntity) {
            if (DrawShapes(p_DebugEntity, p_Renderer) && m_DrawEntityIDs) {
                s_EntitiesToDrawIDFor.insert(p_DebugEntity.m_EntityRef.QueryInterface<ZSpatialEntity>());
            }
        });
    }

    for (ZSpatialEntity* s_SpatialEntity : s_EntitiesToDrawIDFor) {
        DrawDebugEntityID(s_SpatialEntity, p_Renderer);
    }

    p_Renderer->SetDistanceCullingEnabled(false);
}

static bool GetPrimBounds(const ZRenderPrimitiveResource* p_Resource, float4& p_Center, float4& p_HalfSize) {
    if (p_Resource->m_Primitives.size() == 0) {
        return false;
    }

    SVector3 s_Min(FLT_MAX, FLT_MAX, FLT_MAX);
    SVector3 s_Max(-FLT_MAX, -FLT_MAX, -FLT_MAX);

    for (size_t i = 0; i < p_Resource->m_Primitives.size(); ++i) {
        const auto* s_Primitive = static_cast<ZRenderPrimitiveMesh*>(p_Resource->m_Primitives[i].m_pObject);
        const SPrimitiveBufferData& s_BufferData = Globals::PrimitiveBufferData[s_Primitive->m_BufferDataIndex];

        const SVector3 s_Scale(s_BufferData.vPositionScale);
        const SVector3 s_Bias(s_BufferData.vPositionBias);
        const SVector3 s_A = p_Resource->m_vMin * s_Scale + s_Bias;
        const SVector3 s_B = p_Resource->m_vMax * s_Scale + s_Bias;

        s_Min = SVector3(
            std::min({ s_Min.x, s_A.x, s_B.x }),
            std::min({ s_Min.y, s_A.y, s_B.y }),
            std::min({ s_Min.z, s_A.z, s_B.z })
        );
        s_Max = SVector3(
            std::max({ s_Max.x, s_A.x, s_B.x }),
            std::max({ s_Max.y, s_A.y, s_B.y }),
            std::max({ s_Max.z, s_A.z, s_B.z })
        );
    }

    p_Center = float4((s_Min + s_Max) * 0.5f, 1.f);
    p_HalfSize = float4((s_Max - s_Min) * 0.5f, 1.f);

    return true;
}

bool Editor::DrawGizmo(GizmoEntity& p_GizmoEntity, IRenderer* p_Renderer) {
    if (p_GizmoEntity.m_DebugChannel == EDebugChannel::DEBUGCHANNEL_PARTITIONING &&
        p_GizmoEntity.m_TypeName == "ZGateEntity") {
        constexpr uint32_t c_IsOpenId = Hash::Crc32("m_bIsOpen");
        const bool s_IsOpen = p_GizmoEntity.m_EntityRef.GetProperty<bool>(c_IsOpenId).Get();

        if (s_IsOpen && p_GizmoEntity.m_RuntimeResourceID.GetID() !=
            ResId<"[assembly:/geometry/g2/gizmos.wl2?/gizmo_gate_01.prim].pc_prim">) {
            return false;
        }

        if (!s_IsOpen && p_GizmoEntity.m_RuntimeResourceID.GetID() ==
            ResId<"[assembly:/geometry/g2/gizmos.wl2?/gizmo_gate_01.prim].pc_prim">) {
            return false;
        }
    }
    else if (p_GizmoEntity.m_DebugChannel == EDebugChannel::DEBUGCHANNEL_DEFAULT &&
        p_GizmoEntity.m_TypeName == "ZPureWaveModifierEntity" &&
        p_GizmoEntity.m_RuntimeResourceID.GetID() ==
        ResId<"[assembly:/geometry/g2/gizmos.wl2?/unit_circle.prim].pc_prim">
        ) {
        constexpr uint32_t c_RadiusId = Hash::Crc32("m_fRadius");
        const float s_Radius = p_GizmoEntity.m_EntityRef.GetProperty<float>(c_RadiusId).Get();

        if (p_GizmoEntity.m_Transform.XAxis.x != s_Radius) {
            const float4 s_RadiusGizmoScale(s_Radius, s_Radius, s_Radius, 0.f);
            const float4 s_RadiusGizmoTranslate(0.f, 0.f, 0.f, 0.f);

            p_GizmoEntity.m_Transform = SMatrix::ScaleTranslate(s_RadiusGizmoScale, s_RadiusGizmoTranslate);
            p_GizmoEntity.m_IsTransformIdentity = false;
        }
    }

    SMatrix s_Transform;

    if (p_GizmoEntity.m_DebugChannel == EDebugChannel::DEBUGCHANNEL_AI &&
        p_GizmoEntity.m_TypeName == "ZActBehaviorEntity") {
        const TEntityRef<ZSpatialEntity> s_MoveToTransform =
            p_GizmoEntity.m_EntityRef.GetProperty<TEntityRef<ZSpatialEntity>>(c_MoveToTransformId).Get();

        s_Transform = s_MoveToTransform.m_pInterfaceRef->GetObjectToWorldMatrix();
    }
    else {
        s_Transform = p_GizmoEntity.m_SpatialEntity->GetObjectToWorldMatrix();
    }

    if (!p_GizmoEntity.m_IsTransformIdentity) {
        s_Transform = s_Transform * p_GizmoEntity.m_Transform;
    }

    // Culling here instead of in DrawMesh means culled gizmos never read their prim data.
    if (p_GizmoEntity.m_HasBounds && p_Renderer->IsFrustumCullingEnabled()) {
        const float4 s_WorldCenter = s_Transform.WVectorTransform(p_GizmoEntity.m_BoundsCenter);

        if (!p_Renderer->IsOBBInsideViewFrustum(s_WorldCenter, p_GizmoEntity.m_BoundsHalfSize, s_Transform)) {
            return false;
        }
    }

    ZRenderPrimitiveResource* s_pRenderPrimitiveResource =
        static_cast<ZRenderPrimitiveResource*>(p_GizmoEntity.m_PrimResourcePtr.GetResourceData());

    if (!s_pRenderPrimitiveResource) {
        Logger::Error("[Editor] PRIM of {:016x} gizmo isn't installed!", p_GizmoEntity.m_RuntimeResourceID.GetID());
        return false;
    }

    if (!p_GizmoEntity.m_HasBounds) {
        p_GizmoEntity.m_HasBounds = GetPrimBounds(
            s_pRenderPrimitiveResource,
            p_GizmoEntity.m_BoundsCenter,
            p_GizmoEntity.m_BoundsHalfSize
        );
    }

    for (size_t j = 0; j < s_pRenderPrimitiveResource->m_Primitives.size(); ++j) {
        ZRenderPrimitiveMesh* s_pRenderPrimitive =
            static_cast<ZRenderPrimitiveMesh*>(s_pRenderPrimitiveResource->m_Primitives[j].m_pObject);
        SPrimitiveBufferData* s_PrimitiveBufferData =
            &Globals::PrimitiveBufferData[s_pRenderPrimitive->m_BufferDataIndex];

        p_Renderer->DrawMesh(
            s_pRenderPrimitiveResource,
            s_PrimitiveBufferData->m_pVertexBuffers,
            3,
            s_PrimitiveBufferData->m_pIndexBuffer,
            s_Transform,
            s_PrimitiveBufferData->vPositionScale,
            s_PrimitiveBufferData->vPositionBias,
            s_PrimitiveBufferData->vTextureScaleBias,
            p_GizmoEntity.m_Color
        );
    }

    return true;
}

bool Editor::DrawShapes(const DebugEntity& p_DebugEntity, IRenderer* p_Renderer) {
    if (p_DebugEntity.m_TypeName == "ZCoverPlane") {
        DrawShapes(
            p_DebugEntity.m_EntityRef.QueryInterface<ZCoverPlane>(
                m_DebugEntityTypeIds[DebugEntityTypeName::CoverPlane]
            ),
            p_Renderer
        );
    }
    else if (p_DebugEntity.m_TypeName == "ZSoundGateEntity") {
        DrawShapes(
            p_DebugEntity.m_EntityRef.QueryInterface<ZSoundGateEntity>(
                m_DebugEntityTypeIds[DebugEntityTypeName::SoundGateEntity]
            ),
            p_Renderer
        );
    }
    else if (p_DebugEntity.m_TypeName == "ZSequenceEntity") {
        DrawShapes(
            p_DebugEntity.m_EntityRef.QueryInterface<ZSequenceEntity>(
                m_DebugEntityTypeIds[DebugEntityTypeName::SequenceEntity]
            ),
            p_Renderer
        );
    }

    return true;
}

void Editor::DrawShapes(ZSequenceEntity* p_SequenceEntity, IRenderer* p_Renderer) {
    static const SVector4 s_CurveColor = SVector4(1, 1, 0, 1);

    for (const auto& s_Entity : p_SequenceEntity->m_aTracksAndGroups) {
        ZEntityGroup* s_Group = s_Entity.QueryInterface<ZEntityGroup>();

        if (!s_Group) {
            continue;
        }

        for (const auto& s_Entity : s_Group->m_aTracksAndGroups) {
            ZTrajectoryTrackBase* s_Track = s_Entity.QueryInterface<ZTrajectoryTrackBase>();

            if (s_Track) {
                DrawTrajectoryTrack(p_Renderer, s_Track, s_CurveColor, s_Group->m_targetEntity);
            }
        }
    }
}

void Editor::DrawShapes(ZSoundGateEntity* p_SoundGateEntity, IRenderer* p_Renderer) {
    SMatrix s_WorldMatrix = p_SoundGateEntity->GetObjectToWorldMatrix();
    const float4 s_Position = s_WorldMatrix.Trans;

    const float4 s_HalfSize(
        p_SoundGateEntity->m_vLocalSize.x * 0.5f,
        0.f,
        p_SoundGateEntity->m_vLocalSize.y * 0.5f,
        1.f
    );

    p_Renderer->DrawBox3D(
        s_Position,
        s_HalfSize,
        s_WorldMatrix,
        ZColor::UnpackUnsigned(0x3FFF0000)
    );

    const float4 s_SourceOffset(
        0.f,
        -p_SoundGateEntity->m_fThicknessSource,
        0.f,
        0.f
    );

    const float4 s_SourcePosition = s_WorldMatrix.WVectorTransform(s_SourceOffset);

    SMatrix s_SourceMatrix = s_WorldMatrix;
    s_SourceMatrix.Trans = s_SourcePosition;

    p_Renderer->DrawBox3D(
        s_SourcePosition,
        s_HalfSize,
        s_SourceMatrix,
        ZColor::UnpackUnsigned(0x3F008000)
    );

    const float4 s_DestinationOffset(
        0.f,
        p_SoundGateEntity->m_fThicknessDestination,
        0.f,
        0.f
    );

    const float4 s_DestinationPosition = s_WorldMatrix.WVectorTransform(s_DestinationOffset);

    SMatrix s_DestinationMatrix = s_WorldMatrix;
    s_DestinationMatrix.Trans = s_DestinationPosition;

    p_Renderer->DrawBox3D(
        s_DestinationPosition,
        s_HalfSize,
        s_DestinationMatrix,
        ZColor::UnpackUnsigned(0x3F800080)
    );

    if (m_ShowSoundOcclusion) {
        p_Renderer->DrawSphere3D(
            s_WorldMatrix,
            s_Position,
            p_SoundGateEntity->m_fOcclusionMinDistance,
            ZColor::UnpackUnsigned(0xFF00CD00)
        );

        p_Renderer->DrawSphere3D(
            s_WorldMatrix,
            s_Position,
            p_SoundGateEntity->m_fOcclusionMaxDistance,
            ZColor::UnpackUnsigned(0xFF0000FF)
        );
    }
}

void Editor::DrawShapes(ZCoverPlane* p_CoverPlane, IRenderer* p_Renderer) {
    const bool s_CheckNPCValidity = m_DrawInvalidCoverOnNPCError || m_DrawNPCValidation;

    const auto s_NPCValidationError = s_CheckNPCValidity
        ? ZCoverPlaneDebug::CheckNPCValidity(p_CoverPlane)
        : ZCoverPlaneDebug::ENPCValidationError::VE_OK;

    const bool s_HasNPCValidationError =
        m_DrawInvalidCoverOnNPCError &&
        s_NPCValidationError != ZCoverPlaneDebug::ENPCValidationError::VE_OK;

    if (p_CoverPlane->IsCoverValid() && p_CoverPlane->m_bEnabled && !s_HasNPCValidationError) {
        ZCoverPlaneDebug::DrawDebugCoverValid(
            p_CoverPlane,
            p_Renderer,
            m_DrawHeroGuidesSolid,
            m_AlwaysDrawDebugBoxForCollisionValidityCheck
        );
        ZCoverPlaneDebug::DrawDebugNeighborConnectedState(p_CoverPlane, p_Renderer, m_DrawHeroGuidesSolid);
        ZCoverPlaneDebug::DrawDebugCorners(p_CoverPlane, p_Renderer, m_DrawHeroGuidesSolid);
        ZCoverPlaneDebug::DrawDebugHeroPushNPCOverRail(p_CoverPlane, p_Renderer, m_DrawHeroGuidesSolid);
        ZCoverPlaneDebug::DrawDebugRailDebug(p_CoverPlane, p_Renderer);
        ZCoverPlaneDebug::DrawDebugWindowDebug(p_CoverPlane, p_Renderer);
        ZCoverPlaneDebug::DrawDebugPushDebug(p_CoverPlane, p_Renderer, m_DrawHeroGuidesSolid, m_DrawPushDebug);
        ZCoverPlaneDebug::DrawDebugSafeZones(p_CoverPlane, p_Renderer, m_DrawHeroGuidesSolid, m_DrawSafeZones);
        ZCoverPlaneDebug::DrawDebugNPCFlags(p_CoverPlane, p_Renderer, m_DrawNPCFlags);
    }
    else {
        ZCoverPlaneDebug::DrawDebugCoverInvalid(
            p_CoverPlane, p_Renderer,
            m_DrawHeroGuidesSolid,
            m_AlwaysDrawDebugBoxForCollisionValidityCheck
        );
    }

    ZCoverPlaneDebug::DrawDebugNPCValidation(p_CoverPlane, p_Renderer, s_NPCValidationError, m_DrawNPCValidation);
}

template <>
void Editor::DrawShapeOptions<ZSoundGateEntity>() {
    ImGui::Checkbox("Show sound occlusion", &m_ShowSoundOcclusion);
}

template <>
void Editor::DrawShapeOptions<ZCoverPlane>() {
    ImGui::Checkbox("Draw invalid cover on NPC error", &m_DrawInvalidCoverOnNPCError);
    ImGui::Checkbox("Draw hero guides solid", &m_DrawHeroGuidesSolid);
    ImGui::Checkbox("Always draw debug box for collision validity check", &m_AlwaysDrawDebugBoxForCollisionValidityCheck);
    ImGui::Checkbox("Draw push debug", &m_DrawPushDebug);
    ImGui::Checkbox("Draw safe zones", &m_DrawSafeZones);
    ImGui::Checkbox("Draw NPC flags", &m_DrawNPCFlags);
    ImGui::Checkbox("Draw NPC validation", &m_DrawNPCValidation);
}

void Editor::DrawShapeOptions(
    const std::string& p_TypeName,
    bool p_Disabled
) {
    using DrawOptionsFn = void (Editor::*)();

    static const std::unordered_map<std::string, DrawOptionsFn> s_DrawOptions = {
        { "ZSoundGateEntity", &Editor::DrawShapeOptions<ZSoundGateEntity> },
        { "ZCoverPlane", &Editor::DrawShapeOptions<ZCoverPlane> }
    };

    const auto s_It = s_DrawOptions.find(p_TypeName);

    if (s_It == s_DrawOptions.end()) {
        return;
    }

    ImGui::TableNextRow();
    ImGui::TableNextColumn();

    ImGui::Indent();
    ImGui::BeginDisabled(p_Disabled);

    (this->*(s_It->second))();

    ImGui::EndDisabled();
    ImGui::Unindent();
}

void Editor::DrawDebugEntityID(
    ZSpatialEntity* p_Entity,
    IRenderer* p_Renderer
) {
    if (!m_DrawEntityIDs || !p_Entity) {
        return;
    }

    const auto s_CurrentCamera = Functions::GetCurrentCamera->Call();

    if (!s_CurrentCamera) {
        return;
    }

    auto s_CameraTransform = s_CurrentCamera->GetObjectToWorldMatrix();

    s_CameraTransform.Trans =
        p_Entity->GetObjectToWorldMatrix().Trans +
        float4(0.f, 0.f, 0.25f, 0.f);

    const std::string s_Text = fmt::format(
        "{:016X}",
        p_Entity->GetType()->m_nEntityID
    );

    static const SVector4 s_White = ZColor::UnpackUnsigned(0xFFFFFFFF);

    p_Renderer->DrawText3D(
        s_Text.c_str(),
        s_CameraTransform,
        s_White,
        0.1f,
        TextAlignment::Center,
        TextAlignment::Center,
        true
    );
}

void Editor::DrawTrajectoryTrack(
    IRenderer* p_Renderer,
    ZTrajectoryTrackBase* p_Track,
    const SVector4& p_Color,
    ZEntityRef p_TargetEntity
) {
    for (const auto& s_ItemEntity : p_Track->m_aItems) {
        ZMorphemeTrajectorySource* s_Item = s_ItemEntity.m_entityRef.QueryInterface<ZMorphemeTrajectorySource>();

        if (s_Item) {
            DrawTrajectoryItem(
                p_Renderer,
                s_Item,
                p_Track,
                p_Color,
                p_TargetEntity,
                [&](auto* p_Item, auto* p_Track, ZGameTime p_ItemTime, ZEntityRef p_TargetEntity) {
                    return EvaluateTrajectoryWorldPosition(
                        p_Item,
                        p_Track,
                        p_ItemTime,
                        p_Item->m_pAnimationResource.GetResource(),
                        p_TargetEntity
                    );
                }
            );

            continue;
        }

        ZEulerAngleTrajectorySource* s_Item2 = s_ItemEntity.m_entityRef.QueryInterface<ZEulerAngleTrajectorySource>();

        if (s_Item2) {
            DrawTrajectoryItem(
                p_Renderer,
                s_Item2,
                p_Track,
                p_Color,
                p_TargetEntity,
                [&](auto* p_Item, auto* p_Track, ZGameTime p_ItemTime, ZEntityRef p_TargetEntity) {
                    return EvaluateTrajectoryWorldPosition(p_Item, p_Track, p_ItemTime, p_TargetEntity);
                }
            );

            continue;
        }

        ZBezierSplineTrajectorySource* s_Item3 = s_ItemEntity.m_entityRef.QueryInterface<ZBezierSplineTrajectorySource>();

        if (s_Item3) {
            DrawTrajectoryItem(
                p_Renderer,
                s_Item3,
                p_Track,
                p_Color,
                p_TargetEntity,
                [&](auto* p_Item, auto* p_Track, ZGameTime p_ItemTime, ZEntityRef p_TargetEntity) {
                    return EvaluateTrajectoryWorldPosition(p_Item, p_Track, p_ItemTime, p_TargetEntity);
                }
            );
        }
    }
}

template <typename TItem, typename EvaluateFn>
void Editor::DrawTrajectoryItem(
    IRenderer* p_Renderer,
    TItem* p_Item,
    ZTrajectoryTrackBase* p_Track,
    const SVector4& p_Color,
    ZEntityRef p_TargetEntity,
    EvaluateFn&& p_EvaluateFn
) {
    const ZGameTime s_ItemStart = p_Item->m_startTime;
    const ZGameTime s_ItemDuration = p_Item->m_duration;
    const ZGameTime s_ItemEnd = s_ItemStart + s_ItemDuration;

    ZGameTime s_SampleTime = s_ItemStart;
    const ZGameTime s_SampleStep = ZGameTime::FromSeconds(0.02f);

    const SVector3 s_StartPosition = p_EvaluateFn(p_Item, p_Track, s_ItemStart, p_TargetEntity);
    SVector3 s_PreviousSamplePosition = p_EvaluateFn(p_Item, p_Track, s_SampleTime, p_TargetEntity);

    while (s_SampleTime < s_ItemEnd) {
        s_SampleTime += s_SampleStep;

        SVector3 s_CurrentSamplePosition = p_EvaluateFn(p_Item, p_Track, s_SampleTime, p_TargetEntity);

        p_Renderer->DrawLine3D(s_PreviousSamplePosition, s_CurrentSamplePosition, p_Color, p_Color);

        s_PreviousSamplePosition = s_CurrentSamplePosition;
    }

    p_Renderer->DrawSphere3D(SMatrix{}, s_StartPosition, 0.05f, SVector4{ 0.0f, 1.0f, 0.0f, 1.0f });
    p_Renderer->DrawSphere3D(SMatrix{}, s_PreviousSamplePosition, 0.05f, SVector4{ 1.0f, 0.0f, 0.0f, 1.0f });
}

SVector3 Editor::EvaluateTrajectoryWorldPosition(
    ZMorphemeTrajectorySource* p_Item,
    ZTrajectoryTrackBase* p_Track,
    ZGameTime p_ItemTime,
    ZAnimationResource* p_AnimationResource,
    ZEntityRef p_TargetEntity
) {
    ZGameTime s_AnimationTime = p_ItemTime - p_Item->m_startTime;

    SMatrix s_TrajectoryTransform;

    Functions::ZMorphemeTrajectorySource_GetTrajectoryAtTime->Call(p_Item, &s_TrajectoryTransform, s_AnimationTime);

    SMatrix s_WorldTransform;

    switch (p_Item->m_eCoordinateSpace) {
        case ECoordinateSpace::CSPACE_OBJECT_TO_WORLD:
            s_WorldTransform = s_TrajectoryTransform;
            break;
        case ECoordinateSpace::CSPACE_CHARACTER_RELATIVE: {
            SMatrix s_StartWorldTransform;

            p_Track->GetStartWorldTransform(s_StartWorldTransform);

            s_WorldTransform = s_TrajectoryTransform * s_StartWorldTransform;

            break;
        }
        case ECoordinateSpace::CSPACE_OBJECT_TO_PARENT: {
            ZSpatialEntity* s_SpatialEntity = p_TargetEntity.QueryInterface<ZSpatialEntity>();

            if (s_SpatialEntity && s_SpatialEntity->m_pTransformParent) {
                SMatrix s_ParentWorldMatrix = s_SpatialEntity->m_pTransformParent->GetObjectToWorldMatrix();

                s_WorldTransform = s_TrajectoryTransform * s_ParentWorldMatrix;
            }

            break;
        }
        case ECoordinateSpace::CSPACE_SEQUENCE_ORIGIN: {
            SMatrix s_SequenceOrigin;

            s_WorldTransform = s_TrajectoryTransform * SMatrix(p_AnimationResource->m_sequenceOrigin);

            if (p_Track->m_pSequence.m_pInterfaceRef->m_sequenceOrigin) {
                auto s_SequenceOriginEntity = p_Track->m_pSequence.m_pInterfaceRef->m_sequenceOrigin;
                s_SequenceOrigin = s_SequenceOriginEntity.m_pInterfaceRef->GetObjectToWorldMatrix();
            }

            s_WorldTransform = s_TrajectoryTransform * s_SequenceOrigin;

            break;
        }
    }

    return s_WorldTransform.Trans;
}

SVector3 Editor::EvaluateTrajectoryWorldPosition(
    ZEulerAngleTrajectorySource* p_Item,
    ZTrajectoryTrackBase* p_Track,
    ZGameTime p_ItemTime,
    ZEntityRef p_TargetEntity
) {
    ZGameTime s_LocalTime = p_ItemTime - p_Item->m_startTime;
    ZGameTime s_NormalizedTime = s_LocalTime / p_Item->m_duration;

    SMatrix s_TrajectoryTransform;

    Functions::ZEulerAngleTrajectorySource_GetTrajectoryAtTime->Call(p_Item, &s_TrajectoryTransform, s_NormalizedTime);

    SMatrix s_WorldTransform;

    switch (p_Item->m_eCoordinateSpace) {
        case ECoordinateSpace::CSPACE_OBJECT_TO_WORLD:
            s_WorldTransform = s_TrajectoryTransform;
            break;
        case ECoordinateSpace::CSPACE_CHARACTER_RELATIVE: {
            SMatrix s_StartWorldTransform;

            p_Track->GetStartWorldTransform(s_StartWorldTransform);

            s_WorldTransform = s_TrajectoryTransform * s_StartWorldTransform;

            break;
        }
        case ECoordinateSpace::CSPACE_OBJECT_TO_PARENT: {
            ZSpatialEntity* s_SpatialEntity = p_TargetEntity.QueryInterface<ZSpatialEntity>();

            if (s_SpatialEntity && s_SpatialEntity->m_pTransformParent) {
                SMatrix s_ParentWorldMatrix = s_SpatialEntity->m_pTransformParent->GetObjectToWorldMatrix();

                s_WorldTransform = s_TrajectoryTransform * s_ParentWorldMatrix;
            }

            break;
        }
        case ECoordinateSpace::CSPACE_SEQUENCE_ORIGIN: {
            SMatrix s_SequenceOrigin;

            if (p_Track->m_pSequence.m_pInterfaceRef->m_sequenceOrigin) {
                auto s_SequenceOriginEntity = p_Track->m_pSequence.m_pInterfaceRef->m_sequenceOrigin;
                s_SequenceOrigin = s_SequenceOriginEntity.m_pInterfaceRef->GetObjectToWorldMatrix();
            }

            s_WorldTransform = s_TrajectoryTransform * s_SequenceOrigin;

            break;
        }
    }

    return s_WorldTransform.Trans;
}

SVector3 Editor::EvaluateTrajectoryWorldPosition(
    ZBezierSplineTrajectorySource* p_Item,
    ZTrajectoryTrackBase* p_Track,
    ZGameTime p_ItemTime,
    ZEntityRef p_TargetEntity
) {
    ZGameTime s_LocalTime = p_ItemTime - p_Item->m_startTime;
    ZGameTime s_NormalizedTime = s_LocalTime / p_Item->m_duration;

    SMatrix s_TrajectoryTransform;

    Functions::ZBezierSplineTrajectorySource_GetTrajectoryAtTime->Call(p_Item, &s_TrajectoryTransform, s_NormalizedTime);

    SMatrix s_WorldTransform;

    switch (p_Item->m_eCoordinateSpace) {
        case ECoordinateSpace::CSPACE_OBJECT_TO_WORLD:
        case ECoordinateSpace::CSPACE_SEQUENCE_ORIGIN:
            s_WorldTransform = s_TrajectoryTransform;
            break;
        case ECoordinateSpace::CSPACE_CHARACTER_RELATIVE: {
            SMatrix s_StartWorldTransform;

            p_Track->GetStartWorldTransform(s_StartWorldTransform);

            s_WorldTransform = s_TrajectoryTransform * s_StartWorldTransform;

            break;
        }
        case ECoordinateSpace::CSPACE_OBJECT_TO_PARENT: {
            ZSpatialEntity* s_SpatialEntity = p_TargetEntity.QueryInterface<ZSpatialEntity>();

            if (s_SpatialEntity && s_SpatialEntity->m_pTransformParent) {
                SMatrix s_ParentWorldMatrix = s_SpatialEntity->m_pTransformParent->GetObjectToWorldMatrix();

                s_WorldTransform = s_TrajectoryTransform * s_ParentWorldMatrix;
            }

            break;
        }
    }

    return s_WorldTransform.Trans;
}

void Editor::GetDebugEntities(const std::shared_ptr<EntityTreeNode>& p_EntityTreeNode) {
    /*
    * Entity id of queried interface has to be compared with entity id of current node
    * because if current entity is composed entity or if it has exposed interfaces
    * it will have interfaces of it's children.
    *
    * EntityIDMatches method can't be used for ZBoxShapeAspect, ZCapsuleShapeAspect, ZSphereShapeAspect,
    * ZAudioEmitterSpatialAspect, ZAudioEmitterVolumetricAspect and ZClothWireEntity since they are
    * in aspect entity and they don't have entity type.
    */

    if (!p_EntityTreeNode || p_EntityTreeNode->IsMirror ||
        IsSpecialEntityTreeNode(p_EntityTreeNode->Entity) ||
        p_EntityTreeNode->IsPendingDeletion.load(std::memory_order_acquire)) {
        return;
    }

    static const SVector4 s_Color = SVector4(1.f, 1.f, 1.f, 1.f);

    static STypeID* s_CompositeEntityTypeID = (*Globals::TypeRegistry)->GetTypeID("ZCompositeEntity");

    auto s_LightEntity = p_EntityTreeNode->Entity.QueryInterface<ZLightEntity>(
        m_DebugEntityTypeIds[DebugEntityTypeName::LightEntity]
    );
    auto s_DarkLightEntity = p_EntityTreeNode->Entity.QueryInterface<ZDarkLightEntity>(
        m_DebugEntityTypeIds[DebugEntityTypeName::DarkLightEntity]
    );

    if (auto s_CoverPlane = p_EntityTreeNode->Entity.QueryInterface<ZCoverPlane>(
        m_DebugEntityTypeIds[DebugEntityTypeName::CoverPlane]
    )) {
        if (EntityIDMatches(s_CoverPlane, p_EntityTreeNode->EntityId)) {
            AddDebugEntity(p_EntityTreeNode->Entity, "ZCoverPlane", DEBUGCHANNEL_GUIDES_COVER);
        }
    }
    if (auto s_GuideLadder = p_EntityTreeNode->Entity.QueryInterface<ZGuideLadder>(
        m_DebugEntityTypeIds[DebugEntityTypeName::GuideLadder]
    )) {
        if (EntityIDMatches(s_GuideLadder, p_EntityTreeNode->EntityId)) {
            AddGizmoEntity(
                p_EntityTreeNode->Entity,
                "ZGuideLadder",
                DEBUGCHANNEL_GUIDES_LADDERS,
                "m_pHelper"
            );
        }
    }
    else if (auto s_GuideWindow = p_EntityTreeNode->Entity.QueryInterface<ZGuideWindow>(
        m_DebugEntityTypeIds[DebugEntityTypeName::GuideWindow]
    )) {
        if (EntityIDMatches(s_GuideWindow, p_EntityTreeNode->EntityId)) {
            AddGizmoEntity(
                p_EntityTreeNode->Entity,
                "ZGuideWindow",
                DEBUGCHANNEL_GUIDES_WINDOWS,
                "m_pHelper"
            );
        }
    }
    else if (auto s_PFBoxEntity = p_EntityTreeNode->Entity.QueryInterface<ZPFBoxEntity>(
        m_DebugEntityTypeIds[DebugEntityTypeName::PFBoxEntity]
    )) {
        if (EntityIDMatches(s_PFBoxEntity, p_EntityTreeNode->EntityId)) {
            AddGizmoEntity(
                p_EntityTreeNode->Entity,
                "ZPFBoxEntity",
                DEBUGCHANNEL_GUIDES_PATHFINDER,
                "m_pHelper"
            );
        }
    }
    else if (auto s_PFObstacleEntity = p_EntityTreeNode->Entity.QueryInterface<ZPFObstacleEntity>(
        m_DebugEntityTypeIds[DebugEntityTypeName::PFObstacleEntity]
    )) {
        if (EntityIDMatches(s_PFObstacleEntity, p_EntityTreeNode->EntityId)) {
            AddGizmoEntity(
                p_EntityTreeNode->Entity,
                "ZPFObstacleEntity",
                DEBUGCHANNEL_GUIDES_PATHFINDER,
                "m_pHelper"
            );
        }
    }
    else if (auto s_PFSeedPoint = p_EntityTreeNode->Entity.QueryInterface<ZPFSeedPoint>(
        m_DebugEntityTypeIds[DebugEntityTypeName::PFSeedPoint]
    )) {
        if (EntityIDMatches(s_PFSeedPoint, p_EntityTreeNode->EntityId)) {
            AddGizmoEntity(
                p_EntityTreeNode->Entity,
                "ZPFSeedPoint",
                DEBUGCHANNEL_GUIDES_PATHFINDER,
                "m_pHelper"
            );
        }
    }
    else if (auto s_DebugGizmoEntity = p_EntityTreeNode->Entity.QueryInterface<ZDebugGizmoEntity>(
        m_DebugEntityTypeIds[DebugEntityTypeName::DebugGizmoEntity]
    )) {
        if (EntityIDMatches(s_DebugGizmoEntity, p_EntityTreeNode->EntityId)) {
            const ZDebugGizmoEntity_EDrawLayer s_DrawLayer =
                p_EntityTreeNode->Entity.GetProperty<ZDebugGizmoEntity_EDrawLayer>("m_eDrawLayer").Get();
            const EDebugChannel s_DebugChannel = ConvertDrawLayerToDebugChannel(s_DrawLayer);

            AddGizmoEntity(
                p_EntityTreeNode->Entity,
                "ZDebugGizmoEntity",
                s_DebugChannel,
                "m_GizmoGeomRID"
            );
        }
    }
    else if (auto s_PureWaveModifierEntity = p_EntityTreeNode->Entity.QueryInterface<ZPureWaveModifierEntity>(
        m_DebugEntityTypeIds[DebugEntityTypeName::PureWaveModifierEntity]
    )) {
        if (EntityIDMatches(s_PureWaveModifierEntity, p_EntityTreeNode->EntityId)) {
            const float4 s_DirectionGizmoScale(-3.f, -3.f, 3.f, 0.f);
            const float4 s_DirectionGizmoTranslate(0.f, 0.f, 0.f, 0.f);
            const SMatrix s_DirectionGizmoTransform = SMatrix::ScaleTranslate(
                s_DirectionGizmoScale, s_DirectionGizmoTranslate
            );

            const float s_Radius = p_EntityTreeNode->Entity.GetProperty<float>("m_fRadius").Get();
            const float4 s_RadiusGizmoScale(s_Radius, s_Radius, s_Radius, 0.f);
            const float4 s_RadiusGizmoTranslate(0.f, 0.f, 0.f, 0.f);
            const SMatrix s_RadiusGizmoTransform = SMatrix::ScaleTranslate(
                s_RadiusGizmoScale, s_RadiusGizmoTranslate
            );

            AddGizmoEntity(
                p_EntityTreeNode->Entity,
                "ZPureWaveModifierEntity",
                DEBUGCHANNEL_DEFAULT,
                ResId<"[assembly:/geometry/g2/gizmos.wl2?/gizmo_arrow_01.prim].pc_prim">,
                s_Color,
                s_DirectionGizmoTransform
            );

            AddGizmoEntity(
                p_EntityTreeNode->Entity,
                "ZPureWaveModifierEntity",
                DEBUGCHANNEL_DEFAULT,
                ResId<"[assembly:/geometry/g2/gizmos.wl2?/unit_circle.prim].pc_prim">,
                s_Color,
                s_RadiusGizmoTransform
            );
        }
    }
    else if (s_LightEntity || s_DarkLightEntity) {
        if (EntityIDMatches(s_LightEntity, p_EntityTreeNode->EntityId) ||
            EntityIDMatches(s_DarkLightEntity, p_EntityTreeNode->EntityId)
            ) {
            std::string s_TypeName;

            if (s_LightEntity) {
                s_TypeName = "ZLightEntity";
            }
            else {
                s_TypeName = "ZDarkLightEntity";
            }

            const ILightEntity_ELightType s_LightType =
                p_EntityTreeNode->Entity.GetProperty<ILightEntity_ELightType>("m_eLightType").Get();

            switch (s_LightType) {
                case ILightEntity_ELightType::LT_DIRECTIONAL:
                case ILightEntity_ELightType::LT_ENVIRONMENT:
                case ILightEntity_ELightType::LT_AREA_QUAD:
                    AddGizmoEntity(
                        p_EntityTreeNode->Entity,
                        s_TypeName,
                        DEBUGCHANNEL_LIGHT,
                        ResId<"[assembly:/geometry/g2/gizmos.wl2?/gizmo_light_directional_01.prim].pc_prim">
                    );
                    break;
                case ILightEntity_ELightType::LT_OMNI:
                    AddGizmoEntity(
                        p_EntityTreeNode->Entity,
                        s_TypeName,
                        DEBUGCHANNEL_LIGHT,
                        ResId<"[assembly:/geometry/g2/gizmos.wl2?/gizmo_light_01.prim].pc_prim">
                    );
                    break;
                case ILightEntity_ELightType::LT_SPOT:
                case ILightEntity_ELightType::LT_SQUARESPOT:
                    AddGizmoEntity(
                        p_EntityTreeNode->Entity,
                        s_TypeName,
                        DEBUGCHANNEL_LIGHT,
                        ResId<"[assembly:/geometry/g2/gizmos.wl2?/gizmo_light_spot_01.prim].pc_prim">
                    );
                    break;
                case ILightEntity_ELightType::LT_CAPSULE:
                    AddGizmoEntity(
                        p_EntityTreeNode->Entity,
                        s_TypeName,
                        DEBUGCHANNEL_LIGHT,
                        ResId<"[assembly:/geometry/g2/gizmos.wl2?/gizmo_light_capsule_01.prim].pc_prim">
                    );
                    break;
            }
        }
    }
    else if (auto s_BoxReflectionEntity = p_EntityTreeNode->Entity.QueryInterface<ZBoxReflectionEntity>(
        m_DebugEntityTypeIds[DebugEntityTypeName::BoxReflectionEntity]
    )) {
        if (EntityIDMatches(s_BoxReflectionEntity, p_EntityTreeNode->EntityId)) {
            AddGizmoEntity(
                p_EntityTreeNode->Entity,
                "ZBoxReflectionEntity",
                DEBUGCHANNEL_LIGHT,
                ResId<"[assembly:/geometry/g2/gizmos.wl2?/gizmo_cubemap_01.prim].pc_prim">
            );
        }
    }
    else if (auto s_CubemapProbeEntity = p_EntityTreeNode->Entity.QueryInterface<ZCubemapProbeEntity>(
        m_DebugEntityTypeIds[DebugEntityTypeName::CubemapProbeEntity]
    )) {
        if (EntityIDMatches(s_CubemapProbeEntity, p_EntityTreeNode->EntityId)) {
            AddGizmoEntity(
                p_EntityTreeNode->Entity,
                "ZCubemapProbeEntity",
                DEBUGCHANNEL_LIGHT,
                "m_pHelper"
            );
        }
    }
    else if (auto s_VolumeLightEntity = p_EntityTreeNode->Entity.QueryInterface<ZVolumeLightEntity>(
        m_DebugEntityTypeIds[DebugEntityTypeName::VolumeLightEntity]
    )) {
        if (EntityIDMatches(s_VolumeLightEntity, p_EntityTreeNode->EntityId)) {
            AddGizmoEntity(
                p_EntityTreeNode->Entity,
                "ZVolumeLightEntity",
                DEBUGCHANNEL_LIGHT,
                "m_pHelper"
            );
        }
    }
    else if (auto s_ParticleEmitterBoxEntity = p_EntityTreeNode->Entity.QueryInterface<ZParticleEmitterBoxEntity>(
        m_DebugEntityTypeIds[DebugEntityTypeName::ParticleEmitterBoxEntity]
    )) {
        if (EntityIDMatches(s_ParticleEmitterBoxEntity, p_EntityTreeNode->EntityId)) {
            AddGizmoEntity(
                p_EntityTreeNode->Entity,
                "ZParticleEmitterBoxEntity",
                DEBUGCHANNEL_PARTICLES,
                ResId<"[assembly:/geometry/g2/gizmos.wl2?/gizmo_particles_01.prim].pc_prim">
            );
        }
    }
    else if (auto s_ParticleEmitterEmitterEntity = p_EntityTreeNode->Entity.QueryInterface<ZParticleEmitterEmitterEntity>(
        m_DebugEntityTypeIds[DebugEntityTypeName::ParticleEmitterEmitterEntity]
    )) {
        if (EntityIDMatches(s_ParticleEmitterEmitterEntity, p_EntityTreeNode->EntityId)) {
            AddGizmoEntity(
                p_EntityTreeNode->Entity,
                "ZParticleEmitterEmitterEntity",
                DEBUGCHANNEL_PARTICLES,
                ResId<"[assembly:/geometry/g2/gizmos.wl2?/gizmo_particles_01.prim].pc_prim">
            );
        }
    }
    else if (auto s_ParticleEmitterMeshEntity = p_EntityTreeNode->Entity.QueryInterface<ZParticleEmitterMeshEntity>(
        m_DebugEntityTypeIds[DebugEntityTypeName::ParticleEmitterMeshEntity]
    )) {
        if (EntityIDMatches(s_ParticleEmitterMeshEntity, p_EntityTreeNode->EntityId)) {
            AddGizmoEntity(
                p_EntityTreeNode->Entity,
                "ZParticleEmitterMeshEntity",
                DEBUGCHANNEL_PARTICLES,
                ResId<"[assembly:/geometry/g2/gizmos.wl2?/gizmo_particles_01.prim].pc_prim">
            );
        }
    }
    else if (auto s_ParticleEmitterPointEntity = p_EntityTreeNode->Entity.QueryInterface<ZParticleEmitterPointEntity>(
        m_DebugEntityTypeIds[DebugEntityTypeName::ParticleEmitterPointEntity]
    )) {
        if (EntityIDMatches(s_ParticleEmitterPointEntity, p_EntityTreeNode->EntityId)) {
            AddGizmoEntity(
                p_EntityTreeNode->Entity,
                "ZParticleEmitterPointEntity",
                DEBUGCHANNEL_PARTICLES,
                ResId<"[assembly:/geometry/g2/gizmos.wl2?/gizmo_particles_01.prim].pc_prim">
            );
        }
    }
    else if (auto s_ParticleGlobalAttractorEntity = p_EntityTreeNode->Entity.QueryInterface<ZParticleGlobalAttractorEntity>(
        m_DebugEntityTypeIds[DebugEntityTypeName::ParticleGlobalAttractorEntity]
    )) {
        if (EntityIDMatches(s_ParticleGlobalAttractorEntity, p_EntityTreeNode->EntityId)) {
            AddGizmoEntity(p_EntityTreeNode->Entity, "ZParticleGlobalAttractorEntity", DEBUGCHANNEL_PARTICLES, "m_pHelper");
        }
    }
    else if (auto s_ParticleKillVolumeEntity = p_EntityTreeNode->Entity.QueryInterface<ZParticleKillVolumeEntity>(
        m_DebugEntityTypeIds[DebugEntityTypeName::ParticleKillVolumeEntity]
    )) {
        if (EntityIDMatches(s_ParticleKillVolumeEntity, p_EntityTreeNode->EntityId)) {
            AddGizmoEntity(p_EntityTreeNode->Entity, "ZParticleKillVolumeEntity", DEBUGCHANNEL_PARTICLES, "m_pHelper");
        }
    }
    else if (auto s_GateEntity = p_EntityTreeNode->Entity.QueryInterface<ZGateEntity>(
        m_DebugEntityTypeIds[DebugEntityTypeName::GateEntity]
    )) {
        if (EntityIDMatches(s_GateEntity, p_EntityTreeNode->EntityId)) {
            AddGizmoEntity(p_EntityTreeNode->Entity, "ZGateEntity", DEBUGCHANNEL_PARTITIONING, "m_pHelper");
            AddGizmoEntity(p_EntityTreeNode->Entity, "ZGateEntity", DEBUGCHANNEL_PARTITIONING, "m_pHelperClosed");
        }
    }
    else if (auto s_OccluderEntity = p_EntityTreeNode->Entity.QueryInterface<ZOccluderEntity>(
        m_DebugEntityTypeIds[DebugEntityTypeName::OccluderEntity]
    )) {
        if (EntityIDMatches(s_OccluderEntity, p_EntityTreeNode->EntityId)) {
            AddGizmoEntity(p_EntityTreeNode->Entity, "ZOccluderEntity", DEBUGCHANNEL_PARTITIONING, "m_pHelper");
        }
    }
    else if (auto s_DecalsSpawnEntity = p_EntityTreeNode->Entity.QueryInterface<ZDecalsSpawnEntity>(
        m_DebugEntityTypeIds[DebugEntityTypeName::DecalsSpawnEntity]
    )) {
        if (EntityIDMatches(s_DecalsSpawnEntity, p_EntityTreeNode->EntityId)) {
            AddGizmoEntity(p_EntityTreeNode->Entity, "ZDecalsSpawnEntity", DEBUGCHANNEL_DECALS, "m_pHelper");
        }
    }
    else if (auto s_StaticDecalEntity = p_EntityTreeNode->Entity.QueryInterface<ZStaticDecalEntity>(
        m_DebugEntityTypeIds[DebugEntityTypeName::StaticDecalEntity]
    )) {
        if (EntityIDMatches(s_StaticDecalEntity, p_EntityTreeNode->EntityId)) {
            AddGizmoEntity(
                p_EntityTreeNode->Entity,
                "ZStaticDecalEntity",
                DEBUGCHANNEL_DECALS,
                ResId<"[assembly:/geometry/g2/gizmos.wl2?/gizmo_decal_01.prim].pc_prim">
            );
        }
    }
    else if (auto s_LiquidTrailEntity = p_EntityTreeNode->Entity.QueryInterface<ZLiquidTrailEntity>(
        m_DebugEntityTypeIds[DebugEntityTypeName::LiquidTrailEntity]
    )) {
        if (EntityIDMatches(s_LiquidTrailEntity, p_EntityTreeNode->EntityId)) {
            AddGizmoEntity(
                p_EntityTreeNode->Entity,
                "ZLiquidTrailEntity",
                DEBUGCHANNEL_DECALS,
                "m_pHelper"
            );
        }
    }
    else if (auto s_CrowdActorGroupEntity = p_EntityTreeNode->Entity.QueryInterface<ZCrowdActorGroupEntity>(
        m_DebugEntityTypeIds[DebugEntityTypeName::CrowdActorGroupEntity]
    )) {
        if (EntityIDMatches(s_CrowdActorGroupEntity, p_EntityTreeNode->EntityId)) {
            AddGizmoEntity(
                p_EntityTreeNode->Entity,
                "ZCrowdActorGroupEntity",
                DEBUGCHANNEL_CROWD,
                "m_pHelper"
            );
        }
    }
    else if (auto s_CrowdActorGroupFocalPointEntity = p_EntityTreeNode->Entity.QueryInterface<ZCrowdActorGroupFocalPointEntity>(
        m_DebugEntityTypeIds[DebugEntityTypeName::CrowdActorGroupFocalPointEntity]
    )) {
        if (EntityIDMatches(s_CrowdActorGroupFocalPointEntity, p_EntityTreeNode->EntityId)) {
            AddGizmoEntity(
                p_EntityTreeNode->Entity,
                "ZCrowdActorGroupFocalPointEntity",
                DEBUGCHANNEL_CROWD,
                "m_pHelper"
            );
        }
    }
    else if (auto s_CrowdEntity = p_EntityTreeNode->Entity.QueryInterface<ZCrowdEntity>(
        m_DebugEntityTypeIds[DebugEntityTypeName::CrowdEntity]
    )) {
        if (EntityIDMatches(s_CrowdEntity, p_EntityTreeNode->EntityId)) {
            AddGizmoEntity(
                p_EntityTreeNode->Entity,
                "ZCrowdEntity",
                DEBUGCHANNEL_CROWD,
                "m_pGizmo"
            );
        }
    }
    else if (auto s_ManualActorEntity = p_EntityTreeNode->Entity.QueryInterface<ZManualActorEntity>(
        m_DebugEntityTypeIds[DebugEntityTypeName::ManualActorEntity]
    )) {
        if (EntityIDMatches(s_ManualActorEntity, p_EntityTreeNode->EntityId)) {
            AddGizmoEntity(
                p_EntityTreeNode->Entity,
                "ZManualActorEntity",
                DEBUGCHANNEL_CROWD,
                "m_pGizmo"
            );
        }
    }
    else if (auto s_SplineCrowdFlowEntity = p_EntityTreeNode->Entity.QueryInterface<ZSplineCrowdFlowEntity>(
        m_DebugEntityTypeIds[DebugEntityTypeName::SplineCrowdFlowEntity]
    )) {
        if (EntityIDMatches(s_SplineCrowdFlowEntity, p_EntityTreeNode->EntityId)) {
            AddGizmoEntity(
                p_EntityTreeNode->Entity,
                "ZSplineCrowdFlowEntity",
                DEBUGCHANNEL_CROWD,
                "m_pHelper"
            );
        }
    }
    else if (p_EntityTreeNode->Entity.QueryInterface<ZBoxShapeAspect>(
        m_DebugEntityTypeIds[DebugEntityTypeName::BoxShapeAspect]
    )) {
        const bool s_IsCompositeEntity = p_EntityTreeNode->Entity.QueryInterface<ZCompositeEntity>(
            s_CompositeEntityTypeID
        );

        if (!s_IsCompositeEntity) {
            AddGizmoEntity(
                p_EntityTreeNode->Entity,
                "ZBoxShapeAspect",
                DEBUGCHANNEL_PHYSICS,
                ResId<"[assembly:/geometry/g2/gizmos.wl2?/gizmo_colibox.prim].pc_prim">
            );
        }
    }
    else if (p_EntityTreeNode->Entity.QueryInterface<ZCapsuleShapeAspect>(
        m_DebugEntityTypeIds[DebugEntityTypeName::CapsuleShapeAspect]
    )) {
        const bool s_IsCompositeEntity = p_EntityTreeNode->Entity.QueryInterface<ZCompositeEntity>(
            s_CompositeEntityTypeID
        );

        if (!s_IsCompositeEntity) {
            AddGizmoEntity(
                p_EntityTreeNode->Entity,
                "ZCapsuleShapeAspect",
                DEBUGCHANNEL_PHYSICS,
                ResId<"[assembly:/geometry/g2/gizmos.wl2?/gizmo_colicapsule.prim].pc_prim">
            );
        }
    }
    else if (p_EntityTreeNode->Entity.QueryInterface<ZSphereShapeAspect>(
        m_DebugEntityTypeIds[DebugEntityTypeName::SphereShapeAspect]
    )) {
        const bool s_IsCompositeEntity = p_EntityTreeNode->Entity.QueryInterface<ZCompositeEntity>(
            s_CompositeEntityTypeID
        );

        if (!s_IsCompositeEntity) {
            AddGizmoEntity(
                p_EntityTreeNode->Entity,
                "ZSphereShapeAspect",
                DEBUGCHANNEL_PHYSICS,
                ResId<"[assembly:/geometry/g2/gizmos.wl2?/gizmo_colisphere.prim].pc_prim">
            );
        }
    }
    else if (auto s_WindEntity = p_EntityTreeNode->Entity.QueryInterface<ZWindEntity>(
        m_DebugEntityTypeIds[DebugEntityTypeName::WindEntity]
    )) {
        if (EntityIDMatches(s_WindEntity, p_EntityTreeNode->EntityId)) {
            AddGizmoEntity(
                p_EntityTreeNode->Entity,
                "ZWindEntity",
                DEBUGCHANNEL_PHYSICS,
                "m_pHelperGizmo"
            );
        }
    }
    else if (auto s_AISoundConnector = p_EntityTreeNode->Entity.QueryInterface<ZAISoundConnector>(
        m_DebugEntityTypeIds[DebugEntityTypeName::AISoundConnector]
    )) {
        if (EntityIDMatches(s_AISoundConnector, p_EntityTreeNode->EntityId)) {
            AddGizmoEntity(
                p_EntityTreeNode->Entity,
                "ZAISoundConnector",
                DEBUGCHANNEL_AI,
                ResId<"[assembly:/geometry/g2/gizmos.wl2?/gizmo_annotation_01.prim].pc_prim">
            );
        }
    }
    else if (auto s_AISoundConnectorTarget = p_EntityTreeNode->Entity.QueryInterface<ZAISoundConnectorTarget>(
        m_DebugEntityTypeIds[DebugEntityTypeName::AISoundConnectorTarget]
    )) {
        if (EntityIDMatches(s_AISoundConnectorTarget, p_EntityTreeNode->EntityId)) {
            AddGizmoEntity(
                p_EntityTreeNode->Entity,
                "ZAISoundConnectorTarget",
                DEBUGCHANNEL_AI,
                ResId<"[assembly:/geometry/g2/gizmos.wl2?/gizmo_annotation_01.prim].pc_prim">
            );
        }
    }
    else if (auto s_AISoundModifierVolume = p_EntityTreeNode->Entity.QueryInterface<ZAISoundModifierVolume>(
        m_DebugEntityTypeIds[DebugEntityTypeName::AISoundModifierVolume]
    )) {
        if (EntityIDMatches(s_AISoundModifierVolume, p_EntityTreeNode->EntityId)) {
            AddGizmoEntity(
                p_EntityTreeNode->Entity,
                "ZAISoundModifierVolume",
                DEBUGCHANNEL_AI,
                ResId<"[assembly:/geometry/g2/gizmos.wl2?/gizmo_annotation_01.prim].pc_prim">
            );
        }
    }
    else if (auto s_AIVisionBlockerPlane = p_EntityTreeNode->Entity.QueryInterface<ZAIVisionBlockerPlane>(
        m_DebugEntityTypeIds[DebugEntityTypeName::AIVisionBlockerPlane]
    )) {
        if (EntityIDMatches(s_AIVisionBlockerPlane, p_EntityTreeNode->EntityId)) {
            AddGizmoEntity(
                p_EntityTreeNode->Entity,
                "ZAIVisionBlockerPlane",
                DEBUGCHANNEL_AI,
                ResId<"[assembly:/geometry/g2/gizmos.wl2?/gizmo_annotation_01.prim].pc_prim">
            );
        }
    }
    else if (auto s_AgitatedGuardPointEntity = p_EntityTreeNode->Entity.QueryInterface<ZAgitatedGuardPointEntity>(
        m_DebugEntityTypeIds[DebugEntityTypeName::AgitatedGuardPointEntity]
    )) {
        if (EntityIDMatches(s_AgitatedGuardPointEntity, p_EntityTreeNode->EntityId)) {
            float4 s_Axis = float4(0.f, 0.f, 1.f, 0.f);
            SMatrix s_Rotation = SMatrix::RotationAxisAngle(s_Axis, DirectX::XM_PI);

            AddGizmoEntity(
                p_EntityTreeNode->Entity,
                "ZAgitatedGuardPointEntity",
                DEBUGCHANNEL_AI,
                ResId<"[assembly:/geometry/g2/gizmos.wl2?/gizmo_arrow_01.prim].pc_prim">,
                s_Color,
                s_Rotation
            );
        }
    }
    else if (auto s_AgitatedWaypointEntity = p_EntityTreeNode->Entity.QueryInterface<ZAgitatedWaypointEntity>(
        m_DebugEntityTypeIds[DebugEntityTypeName::AgitatedWaypointEntity]
    )) {
        if (EntityIDMatches(s_AgitatedWaypointEntity, p_EntityTreeNode->EntityId)) {
            AddGizmoEntity(
                p_EntityTreeNode->Entity,
                "ZAgitatedWaypointEntity",
                DEBUGCHANNEL_AI,
                "m_pGizmo"
            );
        }
    }
    else if (auto s_CombatActEntity = p_EntityTreeNode->Entity.QueryInterface<ZCombatActEntity>(
        m_DebugEntityTypeIds[DebugEntityTypeName::CombatActEntity]
    )) {
        if (EntityIDMatches(s_CombatActEntity, p_EntityTreeNode->EntityId)) {
            AddGizmoEntity(
                p_EntityTreeNode->Entity,
                "ZCombatActEntity",
                DEBUGCHANNEL_AI,
                "m_pGizmo"
            );
        }
    }
    else if (auto s_LookAtEntity = p_EntityTreeNode->Entity.QueryInterface<ZLookAtEntity>(
        m_DebugEntityTypeIds[DebugEntityTypeName::LookAtEntity]
    )) {
        if (EntityIDMatches(s_LookAtEntity, p_EntityTreeNode->EntityId)) {
            AddGizmoEntity(
                p_EntityTreeNode->Entity,
                "ZLookAtEntity",
                DEBUGCHANNEL_AI,
                "m_pHelper"
            );
        }
    }
    else if (auto s_OutfitProviderEntity = p_EntityTreeNode->Entity.QueryInterface<ZOutfitProviderEntity>(
        m_DebugEntityTypeIds[DebugEntityTypeName::OutfitProviderEntity]
    )) {
        if (EntityIDMatches(s_OutfitProviderEntity, p_EntityTreeNode->EntityId)) {
            AddGizmoEntity(
                p_EntityTreeNode->Entity,
                "ZOutfitProviderEntity",
                DEBUGCHANNEL_AI,
                ResId<"[assembly:/geometry/g2/gizmos.wl2?/gizmo_actor_01.prim].pc_prim">
            );
        }
    }
    else if (auto s_PointOfInterestEntity = p_EntityTreeNode->Entity.QueryInterface<ZPointOfInterestEntity>(
        m_DebugEntityTypeIds[DebugEntityTypeName::PointOfInterestEntity]
    )) {
        if (EntityIDMatches(s_PointOfInterestEntity, p_EntityTreeNode->EntityId)) {
            AddGizmoEntity(
                p_EntityTreeNode->Entity,
                "ZPointOfInterestEntity",
                DEBUGCHANNEL_AI,
                "m_pHelper"
            );
        }
    }
    else if (auto s_ActBehaviorEntity = p_EntityTreeNode->Entity.QueryInterface<ZActBehaviorEntity>(
        m_DebugEntityTypeIds[DebugEntityTypeName::ActBehaviorEntity]
    )) {
        if (EntityIDMatches(s_ActBehaviorEntity, p_EntityTreeNode->EntityId)) {
            const TEntityRef<ZSpatialEntity> s_MoveToTransform =
                p_EntityTreeNode->Entity.GetProperty<TEntityRef<ZSpatialEntity>>("m_rMoveToTransform").Get();

            if (s_MoveToTransform.m_pInterfaceRef) {
                const TEntityRef<ZChildNetworkActEntity> s_Act =
                    p_EntityTreeNode->Entity.GetProperty<TEntityRef<ZChildNetworkActEntity>>("m_rAct").Get();

                if (s_Act.m_pInterfaceRef) {
                    SMatrix s_Transform;

                    s_Transform.Trans = float4(0.f, 0.f, 0.681f, 1.f);

                    AddGizmoEntity(
                        p_EntityTreeNode->Entity,
                        "ZActBehaviorEntity",
                        DEBUGCHANNEL_AI,
                        ResId<"[assembly:/geometry/g2/gizmos.wl2?/gizmo_cut_board_01.prim].pc_prim">,
                        s_Color,
                        s_Transform
                    );
                }

                const ZActBehaviorEntity_ERotationAlignment s_AlignRotation =
                    p_EntityTreeNode->Entity.GetProperty<ZActBehaviorEntity_ERotationAlignment>(
                        "m_AlignRotation"
                    ).Get();

                if (s_AlignRotation != ZActBehaviorEntity_ERotationAlignment::RA_NONE) {
                    const SColorRGB s_Color = p_EntityTreeNode->Entity.GetProperty<SColorRGB>("m_Color").Get();
                    const SVector4 s_Color2 = SVector4(s_Color.r, s_Color.g, s_Color.b, 1.f);

                    AddGizmoEntity(
                        p_EntityTreeNode->Entity,
                        "ZActBehaviorEntity",
                        DEBUGCHANNEL_AI,
                        ResId<"[assembly:/geometry/g2/gizmos.wl2?/gizmo_arrow_act.prim].pc_prim">,
                        s_Color2
                    );
                }

                const bool s_AlignPosition = p_EntityTreeNode->Entity.GetProperty<bool>("m_bAlignPosition").Get();

                if (s_AlignPosition) {
                    AddGizmoEntity(
                        p_EntityTreeNode->Entity,
                        "ZActBehaviorEntity",
                        DEBUGCHANNEL_AI,
                        ResId<"[assembly:/geometry/g2/gizmos.wl2?/gizmo_point_01.prim].pc_prim">
                    );
                }
                else {
                    AddGizmoEntity(
                        p_EntityTreeNode->Entity,
                        "ZActBehaviorEntity",
                        DEBUGCHANNEL_AI,
                        ResId<"[assembly:/geometry/g2/gizmos.wl2?/gizmo_goto_green.prim].pc_prim">
                    );
                }
            }
        }
    }
    else if (auto s_SpawnPointEntity = p_EntityTreeNode->Entity.QueryInterface<ZSpawnPointEntity>(
        m_DebugEntityTypeIds[DebugEntityTypeName::SpawnPointEntity]
    )) {
        if (EntityIDMatches(s_SpawnPointEntity, p_EntityTreeNode->EntityId)) {
            AddGizmoEntity(
                p_EntityTreeNode->Entity,
                "ZSpawnPointEntity",
                DEBUGCHANNEL_AI,
                "m_pGizmo"
            );

            AddGizmoEntity(
                p_EntityTreeNode->Entity,
                "ZSpawnPointEntity",
                DEBUGCHANNEL_AI,
                "m_pAlignGizmo"
            );
        }
    }
    else if (auto s_BystanderPointEntity = p_EntityTreeNode->Entity.QueryInterface<ZBystanderPointEntity>(
        m_DebugEntityTypeIds[DebugEntityTypeName::BystanderPointEntity]
    )) {
        if (EntityIDMatches(s_BystanderPointEntity, p_EntityTreeNode->EntityId)) {
            AddGizmoEntity(
                p_EntityTreeNode->Entity,
                "ZBystanderPointEntity",
                DEBUGCHANNEL_AI,
                "m_pGizmo"
            );
        }
    }
    else if (auto s_WaypointEntity = p_EntityTreeNode->Entity.QueryInterface<ZWaypointEntity>(
        m_DebugEntityTypeIds[DebugEntityTypeName::WaypointEntity]
    )) {
        if (EntityIDMatches(s_WaypointEntity, p_EntityTreeNode->EntityId)) {
            const TEntityRef<ZChildNetworkActEntity> s_Act =
                p_EntityTreeNode->Entity.GetProperty<TEntityRef<ZChildNetworkActEntity>>("m_pAct").Get();

            if (s_Act.m_pInterfaceRef) {
                SMatrix s_Transform;

                s_Transform.Trans = float4(0.f, 0.f, 0.681f, 1.f);

                AddGizmoEntity(
                    p_EntityTreeNode->Entity,
                    "ZWaypointEntity",
                    DEBUGCHANNEL_AI,
                    ResId<"[assembly:/geometry/g2/gizmos.wl2?/gizmo_cut_board_01.prim].pc_prim">,
                    s_Color,
                    s_Transform
                );
            }

            const EWaypointRotationAlignment s_AlignRotation =
                p_EntityTreeNode->Entity.GetProperty<EWaypointRotationAlignment>("m_AlignRotation").Get();

            if (s_AlignRotation != EWaypointRotationAlignment::RA_NONE) {
                AddGizmoEntity(
                    p_EntityTreeNode->Entity,
                    "ZWaypointEntity",
                    DEBUGCHANNEL_AI,
                    ResId<"[assembly:/geometry/g2/gizmos.wl2?/gizmo_arrow_01.prim].pc_prim">
                );
            }

            const bool s_AlignPosition = p_EntityTreeNode->Entity.GetProperty<bool>("m_bAlignPosition").Get();

            if (s_AlignPosition) {
                AddGizmoEntity(
                    p_EntityTreeNode->Entity,
                    "ZWaypointEntity",
                    DEBUGCHANNEL_AI,
                    ResId<"[assembly:/geometry/g2/gizmos.wl2?/gizmo_point_01.prim].pc_prim">
                );
            }
            else {
                AddGizmoEntity(
                    p_EntityTreeNode->Entity,
                    "ZWaypointEntity",
                    DEBUGCHANNEL_AI,
                    ResId<"[assembly:/geometry/g2/gizmos.wl2?/gizmo_goto_green.prim].pc_prim">
                );
            }
        }
    }
    else if (auto s_PostfilterAreaBoxEntit = p_EntityTreeNode->Entity.QueryInterface<ZPostfilterAreaBoxEntity>(
        m_DebugEntityTypeIds[DebugEntityTypeName::PostfilterAreaBoxEntity]
    )) {
        if (EntityIDMatches(s_PostfilterAreaBoxEntit, p_EntityTreeNode->EntityId)) {
            AddGizmoEntity(
                p_EntityTreeNode->Entity,
                "ZPostfilterAreaBoxEntity",
                DEBUGCHANNEL_GAME,
                "m_pHelper"
            );
        }
    }
    else if (auto s_FogBoxEntity = p_EntityTreeNode->Entity.QueryInterface<ZFogBoxEntity>(
        m_DebugEntityTypeIds[DebugEntityTypeName::FogBoxEntity]
    )) {
        if (EntityIDMatches(s_FogBoxEntity, p_EntityTreeNode->EntityId)) {
            AddGizmoEntity(
                p_EntityTreeNode->Entity,
                "ZFogBoxEntity",
                DEBUGCHANNEL_GAME,
                "m_pHelper"
            );
        }
    }
    else if (auto s_BoxVolumeEntity = p_EntityTreeNode->Entity.QueryInterface<ZBoxVolumeEntity>(
        m_DebugEntityTypeIds[DebugEntityTypeName::BoxVolumeEntity]
    )) {
        if (EntityIDMatches(s_BoxVolumeEntity, p_EntityTreeNode->EntityId)) {
            AddGizmoEntity(
                p_EntityTreeNode->Entity,
                "ZBoxVolumeEntity",
                DEBUGCHANNEL_ENGINE,
                "m_pHelper"
            );
        }
    }
    else if (auto s_SphereVolumeEntity = p_EntityTreeNode->Entity.QueryInterface<ZSphereVolumeEntity>(
        m_DebugEntityTypeIds[DebugEntityTypeName::SphereVolumeEntity]
    )) {
        if (EntityIDMatches(s_SphereVolumeEntity, p_EntityTreeNode->EntityId)) {
            AddGizmoEntity(
                p_EntityTreeNode->Entity,
                "ZSphereVolumeEntity",
                DEBUGCHANNEL_ENGINE,
                "m_pHelper"
            );
        }
    }
    else if (auto s_VolumeShapeEntity = p_EntityTreeNode->Entity.QueryInterface<ZVolumeShapeEntity>(
        m_DebugEntityTypeIds[DebugEntityTypeName::VolumeShapeEntity]
    )) {
        if (EntityIDMatches(s_VolumeShapeEntity, p_EntityTreeNode->EntityId)) {
            AddGizmoEntity(
                p_EntityTreeNode->Entity,
                "ZVolumeShapeEntity",
                DEBUGCHANNEL_ENGINE,
                "m_pHelper"
            );
        }
    }
    else if (auto s_CameraEntity = p_EntityTreeNode->Entity.QueryInterface<ZCameraEntity>(
        m_DebugEntityTypeIds[DebugEntityTypeName::CameraEntity]
    )) {
        if (EntityIDMatches(s_CameraEntity, p_EntityTreeNode->EntityId)) {
            AddGizmoEntity(
                p_EntityTreeNode->Entity,
                "ZCameraEntity",
                DEBUGCHANNEL_ENGINE,
                "m_pHelper"
            );
        }
    }
    else if (auto s_OrientationEntity = p_EntityTreeNode->Entity.QueryInterface<ZOrientationEntity>(
        m_DebugEntityTypeIds[DebugEntityTypeName::OrientationEntity]
    )) {
        if (EntityIDMatches(s_OrientationEntity, p_EntityTreeNode->EntityId)) {
            AddGizmoEntity(
                p_EntityTreeNode->Entity,
                "ZOrientationEntity",
                DEBUGCHANNEL_ENGINE,
                "m_pHelper"
            );
        }
    }
    else if (auto s_ScatterContainerEntity = p_EntityTreeNode->Entity.QueryInterface<ZScatterContainerEntity>(
        m_DebugEntityTypeIds[DebugEntityTypeName::ScatterContainerEntity]
    )) {
        if (EntityIDMatches(s_ScatterContainerEntity, p_EntityTreeNode->EntityId)) {
            AddGizmoEntity(
                p_EntityTreeNode->Entity,
                "ZScatterContainerEntity",
                DEBUGCHANNEL_ENGINE,
                "m_pHelperGizmo"
            );
        }
    }
    else if (auto s_TrailShapeEntity = p_EntityTreeNode->Entity.QueryInterface<ZTrailShapeEntity>(
        m_DebugEntityTypeIds[DebugEntityTypeName::TrailShapeEntity]
    )) {
        if (EntityIDMatches(s_TrailShapeEntity, p_EntityTreeNode->EntityId)) {
            AddGizmoEntity(
                p_EntityTreeNode->Entity,
                "ZTrailShapeEntity",
                DEBUGCHANNEL_ENGINE,
                "m_pHelper"
            );
        }
    }
    else if (auto s_SplineEntity = p_EntityTreeNode->Entity.QueryInterface<ZSplineEntity>(
        m_DebugEntityTypeIds[DebugEntityTypeName::SplineEntity]
    )) {
        if (EntityIDMatches(s_SplineEntity, p_EntityTreeNode->EntityId)) {
            AddGizmoEntity(
                p_EntityTreeNode->Entity,
                "ZSplineEntity",
                DEBUGCHANNEL_ENGINE,
                "m_pSplineGizmo"
            );

            AddGizmoEntity(
                p_EntityTreeNode->Entity,
                "ZSplineEntity",
                DEBUGCHANNEL_ENGINE,
                "m_pMarkerGizmo"
            );
        }
    }
    else if (auto s_SplineControlPointEntity = p_EntityTreeNode->Entity.QueryInterface<ZSplineControlPointEntity>(
        m_DebugEntityTypeIds[DebugEntityTypeName::SplineControlPointEntity]
    )) {
        if (EntityIDMatches(s_SplineControlPointEntity, p_EntityTreeNode->EntityId)) {
            AddGizmoEntity(
                p_EntityTreeNode->Entity,
                "ZSplineControlPointEntity",
                DEBUGCHANNEL_ENGINE,
                "m_pControlPointGizmo"
            );
        }
    }
    else if (auto s_SequenceEntity = p_EntityTreeNode->Entity.QueryInterface<ZSequenceEntity>(
        m_DebugEntityTypeIds[DebugEntityTypeName::SequenceEntity]
    )) {
        if (EntityIDMatches(s_SequenceEntity, p_EntityTreeNode->EntityId)) {
            AddDebugEntity(
                p_EntityTreeNode->Entity,
                "ZSequenceEntity",
                DEBUGCHANNEL_ENGINE
            );
        }
    }
    else if (p_EntityTreeNode->Entity.QueryInterface<ZAudioEmitterSpatialAspect>(
        m_DebugEntityTypeIds[DebugEntityTypeName::AudioEmitterSpatialAspect]
    )) {
        const bool s_IsCompositeEntity = p_EntityTreeNode->Entity.QueryInterface<ZCompositeEntity>(
            s_CompositeEntityTypeID
        );

        if (!s_IsCompositeEntity) {
            AddGizmoEntity(
                p_EntityTreeNode->Entity,
                "ZAudioEmitterSpatialAspect",
                DEBUGCHANNEL_SOUND,
                ResId<"[assembly:/geometry/g2/gizmos.wl2?/gizmo_sound_01.prim].pc_prim">
            );
        }
    }
    else if (p_EntityTreeNode->Entity.QueryInterface<ZAudioEmitterVolumetricAspect>(
        m_DebugEntityTypeIds[DebugEntityTypeName::AudioEmitterVolumetricAspect]
    )) {
        const bool s_IsCompositeEntity = p_EntityTreeNode->Entity.QueryInterface<ZCompositeEntity>(
            s_CompositeEntityTypeID
        );

        if (!s_IsCompositeEntity) {
            AddGizmoEntity(
                p_EntityTreeNode->Entity,
                "ZAudioEmitterVolumetricAspect",
                DEBUGCHANNEL_SOUND,
                "m_pHelper"
            );
        }
    }
    else if (auto s_SoundGateEntity = p_EntityTreeNode->Entity.QueryInterface<ZSoundGateEntity>(
        m_DebugEntityTypeIds[DebugEntityTypeName::SoundGateEntity]
    )) {
        if (EntityIDMatches(s_SoundGateEntity, p_EntityTreeNode->EntityId)) {
            AddDebugEntity(
                p_EntityTreeNode->Entity,
                "ZSoundGateEntity",
                DEBUGCHANNEL_SOUND
            );
        }
    }
    else if (p_EntityTreeNode->Entity.QueryInterface<ZClothWireEntity>(
        m_DebugEntityTypeIds[DebugEntityTypeName::ClothWireEntity]
    )) {
        const bool s_IsCompositeEntity = p_EntityTreeNode->Entity.QueryInterface<ZCompositeEntity>(
            s_CompositeEntityTypeID
        );

        if (!s_IsCompositeEntity) {
            AddGizmoEntity(
                p_EntityTreeNode->Entity,
                "ZClothWireEntity",
                DEBUGCHANNEL_CLOTH,
                "m_pHelper"
            );
        }
    }

    for (const auto& [_, s_Child] : p_EntityTreeNode->Children) {
        GetDebugEntities(s_Child);
    }
}

void Editor::AddDebugEntity(
    const ZEntityRef p_EntityRef,
    const std::string& p_TypeName,
    const EDebugChannel p_DebugChannel
) {
    auto s_DebugEntity = std::make_unique<DebugEntity>();

    s_DebugEntity->m_TypeName = p_TypeName;
    s_DebugEntity->m_EntityRef = p_EntityRef;
    s_DebugEntity->m_DebugChannel = p_DebugChannel;
    s_DebugEntity->m_HasGizmo = false;

    StoreDebugEntity(std::move(s_DebugEntity));
}

void Editor::AddGizmoEntity(
    const ZEntityRef p_EntityRef,
    const std::string& p_TypeName,
    const EDebugChannel p_DebugChannel,
    const ZRuntimeResourceID p_RuntimeResourceID,
    const SVector4& p_Color,
    const SMatrix& p_Transform
) {
    ZResourcePtr s_ResourcePtr;

    Globals::ResourceManager->GetResourcePtr(s_ResourcePtr, p_RuntimeResourceID, 0);

    auto s_GizmoEntity = std::make_unique<GizmoEntity>();

    s_GizmoEntity->m_TypeName = p_TypeName;
    s_GizmoEntity->m_EntityRef = p_EntityRef;
    s_GizmoEntity->m_DebugChannel = p_DebugChannel;
    s_GizmoEntity->m_HasGizmo = true;
    s_GizmoEntity->m_SpatialEntity = p_EntityRef.QueryInterface<ZSpatialEntity>();
    s_GizmoEntity->m_RuntimeResourceID = p_RuntimeResourceID;
    s_GizmoEntity->m_PrimResourcePtr = s_ResourcePtr;
    s_GizmoEntity->m_Color = p_Color;
    s_GizmoEntity->m_Transform = p_Transform;
    s_GizmoEntity->m_IsTransformIdentity = DirectX::XMMatrixIsIdentity(p_Transform.DX());

    StoreDebugEntity(std::move(s_GizmoEntity));
}

void Editor::AddGizmoEntity(
    const ZEntityRef p_EntityRef,
    const std::string& p_TypeName,
    const EDebugChannel p_DebugChannel,
    const std::string& p_PropertyName,
    const SVector4& p_Color,
    const SMatrix& p_Transform
) {
    const ZResourcePtr s_ResourcePtr = p_EntityRef.GetProperty<ZResourcePtr>(p_PropertyName).Get();
    const ZRuntimeResourceID s_RuntimeResourceID;

    if (s_ResourcePtr.m_nResourceIndex.val != -1) {
        const ZRuntimeResourceID s_RuntimeResourceID = (*Globals::ResourceContainer)->m_resources[s_ResourcePtr.m_nResourceIndex.val].rid;

        auto s_GizmoEntity = std::make_unique<GizmoEntity>();

        s_GizmoEntity->m_TypeName = p_TypeName;
        s_GizmoEntity->m_EntityRef = p_EntityRef;
        s_GizmoEntity->m_DebugChannel = p_DebugChannel;
        s_GizmoEntity->m_HasGizmo = true;
        s_GizmoEntity->m_SpatialEntity = p_EntityRef.QueryInterface<ZSpatialEntity>();
        s_GizmoEntity->m_RuntimeResourceID = s_RuntimeResourceID;
        s_GizmoEntity->m_PrimResourcePtr = s_ResourcePtr;
        s_GizmoEntity->m_Color = p_Color;
        s_GizmoEntity->m_Transform = p_Transform;
        s_GizmoEntity->m_IsTransformIdentity = DirectX::XMMatrixIsIdentity(p_Transform.DX());

        StoreDebugEntity(std::move(s_GizmoEntity));
    }
    else {
        const uint64_t s_EntityId = p_EntityRef.GetEntity()->GetType()->m_nEntityID;

        Logger::Error("[Editor] Hash of gizmo is missing for entity with {:016x} id and {} type!", s_EntityId, p_TypeName);
    }
}

void Editor::StoreDebugEntity(std::unique_ptr<DebugEntity> p_DebugEntity) {
    const EDebugChannel s_DebugChannel = p_DebugEntity->m_DebugChannel;
    const std::string& s_TypeName = p_DebugEntity->m_TypeName;

    auto& s_Groups = p_DebugEntity->m_HasGizmo
        ? m_DebugChannelToTypeNameToGizmoEntities
        : m_DebugChannelToTypeNameToShapeEntities;

    std::scoped_lock s_Lock(m_DebugEntitiesMutex);

    s_Groups[s_DebugChannel][s_TypeName].push_back(p_DebugEntity.get());

    ++m_DebugChannelToDebugEntityCount[s_DebugChannel];
    ++m_DebugChannelToTypeNameToDebugEntityCount[s_DebugChannel][s_TypeName];

    const ZEntityRef s_EntityRef = p_DebugEntity->m_EntityRef;
    m_EntityRefToDebugEntities[s_EntityRef].push_back(std::move(p_DebugEntity));
}

void Editor::DeleteDebugEntities(
    const std::shared_ptr<EntityTreeNode>& p_RootNode
) {
    std::scoped_lock s_Lock(m_DebugEntitiesMutex);

    // Group vectors can be large, so each one is filtered once after all removed entities are known.
    std::unordered_set<DebugEntity*> s_RemovedDebugEntities;
    std::unordered_set<std::vector<DebugEntity*>*> s_AffectedGroups;
    std::vector<ZEntityRef> s_EntitiesToErase;

    std::queue<std::shared_ptr<EntityTreeNode>> s_Nodes;
    s_Nodes.push(p_RootNode);

    while (!s_Nodes.empty()) {
        const auto s_Node = s_Nodes.front();
        s_Nodes.pop();

        const auto s_Iterator = m_EntityRefToDebugEntities.find(s_Node->Entity);

        if (s_Iterator != m_EntityRefToDebugEntities.end()) {
            for (const auto& s_DebugEntity : s_Iterator->second) {
                const EDebugChannel s_DebugChannel = s_DebugEntity->m_DebugChannel;
                const std::string& s_TypeName = s_DebugEntity->m_TypeName;

                auto& s_ChannelCount = m_DebugChannelToDebugEntityCount[s_DebugChannel];
                auto& s_TypeCount = m_DebugChannelToTypeNameToDebugEntityCount[s_DebugChannel][s_TypeName];

                if (s_ChannelCount > 0) {
                    --s_ChannelCount;
                }

                if (s_TypeCount > 0) {
                    --s_TypeCount;
                }

                auto& s_Groups = s_DebugEntity->m_HasGizmo
                    ? m_DebugChannelToTypeNameToGizmoEntities
                    : m_DebugChannelToTypeNameToShapeEntities;

                s_RemovedDebugEntities.insert(s_DebugEntity.get());
                s_AffectedGroups.insert(&s_Groups[s_DebugChannel][s_TypeName]);
            }

            s_EntitiesToErase.push_back(s_Node->Entity);
        }

        for (const auto& [_, s_Child] : s_Node->Children) {
            s_Nodes.push(s_Child);
        }
    }

    for (auto* s_Group : s_AffectedGroups) {
        std::erase_if(*s_Group, [&](DebugEntity* p_DebugEntity) {
            return s_RemovedDebugEntities.contains(p_DebugEntity);
        });
    }

    for (const auto& s_Entity : s_EntitiesToErase) {
        m_EntityRefToDebugEntities.erase(s_Entity);
    }
}

EDebugChannel Editor::ConvertDrawLayerToDebugChannel(const ZDebugGizmoEntity_EDrawLayer p_DrawLayer) {
    switch (p_DrawLayer) {
        case ZDebugGizmoEntity_EDrawLayer::DL_DEFAULT: return DEBUGCHANNEL_DEFAULT;
        case ZDebugGizmoEntity_EDrawLayer::DL_LIGHT: return DEBUGCHANNEL_LIGHT;
        case ZDebugGizmoEntity_EDrawLayer::DL_PARTICLES: return DEBUGCHANNEL_PARTICLES;
        case ZDebugGizmoEntity_EDrawLayer::DL_PARTITIONING: return DEBUGCHANNEL_PARTITIONING;
        case ZDebugGizmoEntity_EDrawLayer::DL_DECALS: return DEBUGCHANNEL_DECALS;
        case ZDebugGizmoEntity_EDrawLayer::DL_CROWD: return DEBUGCHANNEL_CROWD;
        case ZDebugGizmoEntity_EDrawLayer::DL_PHYSICS: return DEBUGCHANNEL_PHYSICS;
        case ZDebugGizmoEntity_EDrawLayer::DL_HERO: return DEBUGCHANNEL_HERO;
        case ZDebugGizmoEntity_EDrawLayer::DL_AI: return DEBUGCHANNEL_AI;
        case ZDebugGizmoEntity_EDrawLayer::DL_AI_GRID: return DEBUGCHANNEL_AI_GRID;
        case ZDebugGizmoEntity_EDrawLayer::DL_AI_SITUATION: return DEBUGCHANNEL_AI_SITUATION;
        case ZDebugGizmoEntity_EDrawLayer::DL_AI_AREA: return DEBUGCHANNEL_AI_AREA;
        case ZDebugGizmoEntity_EDrawLayer::DL_NPC_LOCOMOTION: return DEBUGCHANNEL_NPC_LOCOMOTION;
        case ZDebugGizmoEntity_EDrawLayer::DL_GAME: return DEBUGCHANNEL_GAME;
        case ZDebugGizmoEntity_EDrawLayer::DL_ALIGNMENT: return DEBUGCHANNEL_ALIGNMENT;
        case ZDebugGizmoEntity_EDrawLayer::DL_ENGINE: return DEBUGCHANNEL_ENGINE;
        case ZDebugGizmoEntity_EDrawLayer::DL_SOUND: return DEBUGCHANNEL_SOUND;
        case ZDebugGizmoEntity_EDrawLayer::DL_ANIMATION: return DEBUGCHANNEL_ANIMATION;
        case ZDebugGizmoEntity_EDrawLayer::DL_CLOTH: return DEBUGCHANNEL_CLOTH;
        case ZDebugGizmoEntity_EDrawLayer::DL_SOUND_PARTITIONING: return DEBUGCHANNEL_SOUND_PARTITIONING;
        case ZDebugGizmoEntity_EDrawLayer::DL_UI: return DEBUGCHANNEL_UI;
        default: return DEBUGCHANNEL_NONE;
    }
}

bool Editor::EntityIDMatches(void* p_Interface, const uint64 p_EntityID) {
    auto s_EntityType = reinterpret_cast<ZEntityType**>(reinterpret_cast<uintptr_t>(p_Interface) + 8);

    if (s_EntityType && *s_EntityType && (*s_EntityType)->m_nEntityID == p_EntityID) {
        return true;
    }

    return false;
}

bool Editor::RayCastDebugEntities(const SVector3& p_WorldPosition, const SVector3& p_Direction) {
    RayCastResult s_Result;

    RayCastGizmos(p_WorldPosition, p_Direction, s_Result);
    RayCastShapes(p_WorldPosition, p_Direction, s_Result);

    if (!s_Result.m_Entity) {
        if (m_raycastLogging) {
            Logger::Debug("[Editor] RayCastDebugEntities found no hits.");
        }

        QueueTask([this] { m_SelectedDebugEntity = {}; });

        return false;
    }

    const ZEntityRef s_Entity = s_Result.m_Entity;

    // The update thread clears it when the entity is deleted, so it also owns the writes.
    QueueTask([this, s_Entity] { m_SelectedDebugEntity = s_Entity; });

    if (m_raycastLogging) {
        Logger::Debug(
            "[Editor] RayCastDebugEntities hit '{}' (channel {}) at distance {}",
            s_Result.m_TypeName,
            static_cast<int32_t>(s_Result.m_DebugChannel),
            s_Result.m_Distance
        );
    }

    const auto s_SceneCtx = Globals::Hitman5Module->m_pEntitySceneContext;

    for (int i = 0; i < s_SceneCtx->m_aLoadedBricks.size(); ++i) {
        const auto& s_Brick = s_SceneCtx->m_aLoadedBricks[i];

        if (s_Entity.IsAnyParent(s_Brick.m_EntityRef)) {
            Logger::Debug(
                "[Editor] Found debug entity in brick {} (idx = {}).",
                s_Brick.m_RuntimeResourceID,
                i
            );

            m_SelectedBrickIndex = i;
            break;
        }
    }

    if (s_Entity.GetEntity() &&
        s_Entity.GetEntity()->GetType()) {
        const auto& s_Type = *s_Entity.GetEntity()->GetType();
        const auto& s_Interfaces = *s_Type.m_pInterfaceData;

        Logger::Trace(
            "[Editor] Hit entity of type '{}' with id '{:x}'.",
            s_Interfaces[0].m_Type->GetTypeInfo()->pszTypeName,
            s_Type.m_nEntityID
        );
    }

    std::shared_lock s_TreeLock(m_CachedEntityTreeMutex);
    OnSelectEntity(s_Entity, true, std::nullopt);

    return true;
}

void Editor::RayCastGizmos(const SVector3& p_WorldPosition, const SVector3& p_Direction, RayCastResult& p_Result) {
    if (!m_DrawGizmos) {
        return;
    }

    DirectX::SimpleMath::Ray s_Ray(
        DirectX::SimpleMath::Vector3(p_WorldPosition.x, p_WorldPosition.y, p_WorldPosition.z),
        DirectX::SimpleMath::Vector3(p_Direction.x, p_Direction.y, p_Direction.z)
    );
    float s_ClosestDistance = FLT_MAX;
    ZEntityRef s_HitEntity;
    std::string s_HitEntityTypeName;
    EDebugChannel s_HitEntityDebugChannel{};

    {
        std::scoped_lock s_Lock(m_DebugEntitiesMutex);

        ForEachDrawnDebugEntity(true, [&](DebugEntity& p_DebugEntity) {
            GizmoEntity* s_GizmoEntity = static_cast<GizmoEntity*>(&p_DebugEntity);

            ZRenderPrimitiveResource* s_RenderPrimitiveResource =
                static_cast<ZRenderPrimitiveResource*>(s_GizmoEntity->m_PrimResourcePtr.GetResourceData());

            if (!s_RenderPrimitiveResource) {
                return;
            }

            SVector3 s_Center = (s_RenderPrimitiveResource->m_vMin + s_RenderPrimitiveResource->m_vMax) * 0.5f;
            SVector3 s_Extents = (s_RenderPrimitiveResource->m_vMax - s_RenderPrimitiveResource->m_vMin) * 0.5f;

            DirectX::BoundingBox s_Box(
                DirectX::SimpleMath::Vector3(s_Center.x, s_Center.y, s_Center.z),
                DirectX::SimpleMath::Vector3(s_Extents.x, s_Extents.y, s_Extents.z)
            );

            SMatrix s_Transform;

            if (s_GizmoEntity->m_TypeName == "ZActBehaviorEntity") {
                const TEntityRef<ZSpatialEntity> s_MoveToTransform =
                    s_GizmoEntity->m_EntityRef.GetProperty<TEntityRef<ZSpatialEntity>>(c_MoveToTransformId).Get();

                s_Transform = s_MoveToTransform.m_pInterfaceRef->GetObjectToWorldMatrix() * s_GizmoEntity->m_Transform;
            }
            else {
                s_Transform = s_GizmoEntity->m_SpatialEntity->GetObjectToWorldMatrix();
            }

            DirectX::XMMATRIX s_Transform2 =
                DirectX::XMLoadFloat4x4(reinterpret_cast<const DirectX::XMFLOAT4X4*>(&s_Transform));

            s_Box.Transform(s_Box, s_Transform2);

            float s_Distance = 0.f;

            if (s_Ray.Intersects(s_Box, s_Distance) && s_Distance < p_Result.m_Distance && s_Distance <= 200.f) {
                p_Result.m_Distance = s_Distance;
                p_Result.m_Entity = s_GizmoEntity->m_EntityRef;
                p_Result.m_TypeName = s_GizmoEntity->m_TypeName;
                p_Result.m_DebugChannel = s_GizmoEntity->m_DebugChannel;
            }
        });
    }
}

void Editor::RayCastShapes(const SVector3& p_WorldPosition, const SVector3& p_Direction, RayCastResult& p_Result) {
    if (!m_DrawShapes) {
        return;
    }

    DirectX::SimpleMath::Ray s_Ray(
        DirectX::SimpleMath::Vector3(
            p_WorldPosition.x,
            p_WorldPosition.y,
            p_WorldPosition.z
        ),
        DirectX::SimpleMath::Vector3(
            p_Direction.x,
            p_Direction.y,
            p_Direction.z
        )
    );

    std::scoped_lock s_Lock(m_DebugEntitiesMutex);

    ForEachDrawnDebugEntity(false, [&](DebugEntity& p_DebugEntity) {
        float s_Distance = FLT_MAX;
        bool s_Hit = false;

        if (p_DebugEntity.m_TypeName == "ZSoundGateEntity") {
            auto s_SoundGateEntity = p_DebugEntity.m_EntityRef.QueryInterface<ZSoundGateEntity>(
                m_DebugEntityTypeIds[DebugEntityTypeName::SoundGateEntity]
            );

            if (!s_SoundGateEntity) {
                return;
            }

            s_Hit = RayCastShape(
                s_Ray,
                s_SoundGateEntity,
                s_Distance
            );
        }
        else if (p_DebugEntity.m_TypeName == "ZSequenceEntity") {
            auto s_SequenceEntity = p_DebugEntity.m_EntityRef.QueryInterface<ZSequenceEntity>(
                m_DebugEntityTypeIds[DebugEntityTypeName::SequenceEntity]
            );

            if (!s_SequenceEntity) {
                return;
            }

            s_Hit = RayCastShape(
                s_Ray,
                s_SequenceEntity,
                s_Distance
            );
        }
        else if (p_DebugEntity.m_TypeName == "ZCoverPlane") {
            auto s_CoverPlane = p_DebugEntity.m_EntityRef.QueryInterface<ZCoverPlane>(
                m_DebugEntityTypeIds[DebugEntityTypeName::CoverPlane]
            );

            if (!s_CoverPlane) {
                return;
            }

            s_Hit = RayCastShape(
                s_Ray,
                s_CoverPlane,
                s_Distance
            );
        }

        if (s_Hit && s_Distance < p_Result.m_Distance && s_Distance <= 200.f) {
            p_Result.m_Distance = s_Distance;
            p_Result.m_Entity = p_DebugEntity.m_EntityRef;
            p_Result.m_TypeName = p_DebugEntity.m_TypeName;
            p_Result.m_DebugChannel = p_DebugEntity.m_DebugChannel;
        }
    });
}

bool Editor::RayCastShape(
    const DirectX::SimpleMath::Ray& p_Ray,
    ZSoundGateEntity* p_SoundGateEntity,
    float& p_Distance
) {
    const SMatrix s_WorldMatrix = p_SoundGateEntity->GetObjectToWorldMatrix();

    const SVector3 s_Center{ 0.f, 0.f, 0.f };

    const SVector3 s_Extents{
        p_SoundGateEntity->m_vLocalSize.x,
        p_SoundGateEntity->m_fThicknessSource +
            p_SoundGateEntity->m_fThicknessDestination,
        p_SoundGateEntity->m_vLocalSize.y
    };

    return RayIntersectsBox(
        p_Ray,
        s_WorldMatrix,
        s_Center,
        s_Extents,
        p_Distance
    );
}

bool Editor::RayCastShape(
    const DirectX::SimpleMath::Ray& p_Ray,
    ZSequenceEntity* p_SequenceEntity,
    float& p_Distance
) {
    bool s_Hit = false;

    for (const auto& s_Entity : p_SequenceEntity->m_aTracksAndGroups) {
        ZEntityGroup* s_Group = s_Entity.QueryInterface<ZEntityGroup>();

        if (!s_Group) {
            continue;
        }

        for (const auto& s_Entity : s_Group->m_aTracksAndGroups) {
            ZTrajectoryTrackBase* s_Track =
                s_Entity.QueryInterface<ZTrajectoryTrackBase>();

            if (!s_Track) {
                continue;
            }

            if (RayCastTrajectoryTrack(
                p_Ray,
                s_Track,
                s_Group->m_targetEntity,
                p_Distance
            )) {
                s_Hit = true;
            }
        }
    }

    return s_Hit;
}

bool Editor::RayCastShape(
    const DirectX::SimpleMath::Ray& p_Ray,
    ZCoverPlane* p_CoverPlane,
    float& p_Distance
) {
    float4 s_EdgePoints[4];
    p_CoverPlane->CalcEdgePoints(s_EdgePoints);

    const auto s_ToVector3 = [](const float4& p_Point) {
        return DirectX::SimpleMath::Vector3(
            p_Point.x,
            p_Point.y,
            p_Point.z
        );
        };

    const auto s_P0 = s_ToVector3(s_EdgePoints[0]);
    const auto s_P1 = s_ToVector3(s_EdgePoints[1]);
    const auto s_P2 = s_ToVector3(s_EdgePoints[2]);
    const auto s_P3 = s_ToVector3(s_EdgePoints[3]);

    float s_Distance1 = FLT_MAX;
    float s_Distance2 = FLT_MAX;

    const bool s_Hit1 = p_Ray.Intersects(
        s_P0,
        s_P1,
        s_P2,
        s_Distance1
    );

    const bool s_Hit2 = p_Ray.Intersects(
        s_P2,
        s_P1,
        s_P3,
        s_Distance2
    );

    if (!s_Hit1 && !s_Hit2) {
        return false;
    }

    p_Distance = std::min(s_Distance1, s_Distance2);

    return true;
}

bool Editor::RayCastTrajectoryTrack(
    const DirectX::SimpleMath::Ray& p_Ray,
    ZTrajectoryTrackBase* p_Track,
    ZEntityRef p_TargetEntity,
    float& p_Distance
) {
    bool s_Hit = false;

    for (const auto& s_ItemEntity : p_Track->m_aItems) {
        ZMorphemeTrajectorySource* s_Item =
            s_ItemEntity.m_entityRef.QueryInterface<ZMorphemeTrajectorySource>();

        if (s_Item) {
            s_Hit |= RayCastTrajectoryItem(
                p_Ray,
                s_Item,
                p_Track,
                p_TargetEntity,
                p_Distance,
                [&](auto* p_Item, auto* p_Track, ZGameTime p_ItemTime, ZEntityRef p_TargetEntity) {
                    return EvaluateTrajectoryWorldPosition(
                        p_Item,
                        p_Track,
                        p_ItemTime,
                        p_Item->m_pAnimationResource.GetResource(),
                        p_TargetEntity
                    );
                }
            );

            continue;
        }

        ZEulerAngleTrajectorySource* s_Item2 =
            s_ItemEntity.m_entityRef.QueryInterface<ZEulerAngleTrajectorySource>();

        if (s_Item2) {
            s_Hit |= RayCastTrajectoryItem(
                p_Ray,
                s_Item2,
                p_Track,
                p_TargetEntity,
                p_Distance,
                [&](auto* p_Item, auto* p_Track, ZGameTime p_ItemTime, ZEntityRef p_TargetEntity) {
                    return EvaluateTrajectoryWorldPosition(
                        p_Item,
                        p_Track,
                        p_ItemTime,
                        p_TargetEntity
                    );
                }
            );

            continue;
        }

        ZBezierSplineTrajectorySource* s_Item3 =
            s_ItemEntity.m_entityRef.QueryInterface<ZBezierSplineTrajectorySource>();

        if (s_Item3) {
            s_Hit |= RayCastTrajectoryItem(
                p_Ray,
                s_Item3,
                p_Track,
                p_TargetEntity,
                p_Distance,
                [&](auto* p_Item, auto* p_Track, ZGameTime p_ItemTime, ZEntityRef p_TargetEntity) {
                    return EvaluateTrajectoryWorldPosition(
                        p_Item,
                        p_Track,
                        p_ItemTime,
                        p_TargetEntity
                    );
                }
            );
        }
    }

    return s_Hit;
}

template <typename TItem, typename EvaluateFn>
bool Editor::RayCastTrajectoryItem(
    const DirectX::SimpleMath::Ray& p_Ray,
    TItem* p_Item,
    ZTrajectoryTrackBase* p_Track,
    ZEntityRef p_TargetEntity,
    float& p_Distance,
    EvaluateFn&& p_EvaluateFn
) {
    static constexpr float s_TrajectoryPickRadius = 0.1f;
    static constexpr float s_EndpointRadius = 0.1f;

    const ZGameTime s_ItemStart = p_Item->m_startTime;
    const ZGameTime s_ItemEnd = s_ItemStart + p_Item->m_duration;

    ZGameTime s_SampleTime = s_ItemStart;
    const ZGameTime s_SampleStep = ZGameTime::FromSeconds(0.02f);

    const SVector3 s_StartPosition = p_EvaluateFn(p_Item, p_Track, s_ItemStart, p_TargetEntity);

    SVector3 s_PreviousSamplePosition = s_StartPosition;

    bool s_Hit = false;

    float s_Distance;

    if (RayIntersectsSphere(
        p_Ray,
        s_StartPosition,
        s_EndpointRadius,
        s_Distance
    ) &&
        s_Distance < p_Distance) {
        p_Distance = s_Distance;
        s_Hit = true;
    }

    while (s_SampleTime < s_ItemEnd) {
        s_SampleTime = std::min(
            s_SampleTime + s_SampleStep,
            s_ItemEnd
        );

        const SVector3 s_CurrentSamplePosition =
            p_EvaluateFn(
                p_Item,
                p_Track,
                s_SampleTime,
                p_TargetEntity
            );

        if (RayIntersectsTrajectorySegment(
            p_Ray,
            s_PreviousSamplePosition,
            s_CurrentSamplePosition,
            s_TrajectoryPickRadius,
            s_Distance
        ) &&
            s_Distance < p_Distance) {
            p_Distance = s_Distance;
            s_Hit = true;
        }

        s_PreviousSamplePosition = s_CurrentSamplePosition;
    }

    if (RayIntersectsSphere(
        p_Ray,
        s_PreviousSamplePosition,
        s_EndpointRadius,
        s_Distance
    ) && s_Distance < p_Distance) {
        p_Distance = s_Distance;
        s_Hit = true;
    }

    return s_Hit;
}

bool Editor::RayIntersectsTrajectorySegment(
    const DirectX::SimpleMath::Ray& p_Ray,
    const SVector3& p_Start,
    const SVector3& p_End,
    float p_Radius,
    float& p_Distance
) {
    const DirectX::SimpleMath::Vector3 s_RayOrigin = p_Ray.position;
    const DirectX::SimpleMath::Vector3 s_RayDirection = p_Ray.direction;

    const DirectX::SimpleMath::Vector3 s_Start(p_Start.x, p_Start.y, p_Start.z);
    const DirectX::SimpleMath::Vector3 s_End(p_End.x, p_End.y, p_End.z);

    const DirectX::SimpleMath::Vector3 s_SegmentDirection = s_End - s_Start;
    const DirectX::SimpleMath::Vector3 s_Offset = s_RayOrigin - s_Start;

    const float s_A = s_RayDirection.Dot(s_RayDirection);
    const float s_B = s_RayDirection.Dot(s_SegmentDirection);
    const float s_C = s_SegmentDirection.Dot(s_SegmentDirection);
    const float s_D = s_RayDirection.Dot(s_Offset);
    const float s_E = s_SegmentDirection.Dot(s_Offset);

    if (s_C <= FLT_EPSILON) {
        return false;
    }

    const float s_Denominator = s_A * s_C - s_B * s_B;

    float s_RayT;
    float s_SegmentT;

    if (std::abs(s_Denominator) > FLT_EPSILON) {
        s_RayT = (s_B * s_E - s_C * s_D) / s_Denominator;
        s_SegmentT = (s_A * s_E - s_B * s_D) / s_Denominator;
    }
    else {
        s_RayT = 0.f;
        s_SegmentT = s_E / s_C;
    }

    s_RayT = std::max(s_RayT, 0.f);
    s_SegmentT = std::clamp(s_SegmentT, 0.f, 1.f);

    // Recalculate the closest point on the ray after clamping the segment.
    s_RayT = std::max(
        (s_B * s_SegmentT - s_D) / s_A,
        0.f
    );

    // Recalculate the segment point in case clamping the ray changed it.
    s_SegmentT = std::clamp(
        (s_B * s_RayT + s_E) / s_C,
        0.f,
        1.f
    );

    // And one final ray update for the clamped segment point.
    s_RayT = std::max(
        (s_B * s_SegmentT - s_D) / s_A,
        0.f
    );

    const DirectX::SimpleMath::Vector3 s_ClosestRayPoint =
        s_RayOrigin + s_RayDirection * s_RayT;

    const DirectX::SimpleMath::Vector3 s_ClosestSegmentPoint =
        s_Start + s_SegmentDirection * s_SegmentT;

    if (DirectX::SimpleMath::Vector3::DistanceSquared(
        s_ClosestRayPoint,
        s_ClosestSegmentPoint
    ) > p_Radius * p_Radius) {
        return false;
    }

    p_Distance = DirectX::SimpleMath::Vector3::Distance(s_RayOrigin, s_ClosestRayPoint);

    return true;
}

bool Editor::RayIntersectsBox(
    const DirectX::SimpleMath::Ray& p_Ray,
    const SMatrix& p_Transform,
    const SVector3& p_Center,
    const SVector3& p_Extents,
    float& p_Distance
) {
    const DirectX::XMMATRIX s_WorldMatrix = DirectX::XMLoadFloat4x4(
        reinterpret_cast<const DirectX::XMFLOAT4X4*>(&p_Transform)
    );

    const DirectX::XMMATRIX s_InverseWorldMatrix = XMMatrixInverse(nullptr, s_WorldMatrix);

    const DirectX::SimpleMath::Vector3 s_LocalPosition =
        DirectX::SimpleMath::Vector3::Transform(p_Ray.position, s_InverseWorldMatrix);

    const DirectX::SimpleMath::Vector3 s_LocalDirection =
        DirectX::SimpleMath::Vector3::TransformNormal(p_Ray.direction, s_InverseWorldMatrix);

    const DirectX::SimpleMath::Ray s_LocalRay(s_LocalPosition, s_LocalDirection);

    const DirectX::BoundingBox s_Box(
        DirectX::SimpleMath::Vector3(p_Center.x, p_Center.y, p_Center.z),
        DirectX::SimpleMath::Vector3(p_Extents.x, p_Extents.y, p_Extents.z)
    );

    float s_LocalDistance;

    if (!s_LocalRay.Intersects(s_Box, s_LocalDistance)) {
        return false;
    }

    const DirectX::SimpleMath::Vector3 s_LocalHitPosition =
        s_LocalPosition + s_LocalDirection * s_LocalDistance;

    const DirectX::SimpleMath::Vector3 s_WorldHitPosition =
        DirectX::SimpleMath::Vector3::Transform(s_LocalHitPosition, s_WorldMatrix);

    p_Distance = DirectX::SimpleMath::Vector3::Distance(p_Ray.position, s_WorldHitPosition);

    return true;
}

bool Editor::RayIntersectsSphere(
    const DirectX::SimpleMath::Ray& p_Ray,
    const SVector3& p_Position,
    float p_Radius,
    float& p_Distance
) {
    const DirectX::BoundingSphere s_Sphere(
        DirectX::SimpleMath::Vector3(
            p_Position.x,
            p_Position.y,
            p_Position.z
        ),
        p_Radius
    );

    return p_Ray.Intersects(s_Sphere, p_Distance);
}