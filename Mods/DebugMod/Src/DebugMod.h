#pragma once

#include <shared_mutex>
#include <random>
#include <unordered_map>
#include <map>
#include <set>

#include "IPluginInterface.h"
#include <Glacier/ZMorpheme.h>

#include <Glacier/ZInput.h>
#include <Glacier/ZEntity.h>
#include <Glacier/ZResource.h>
#include "Glacier/ZScene.h"
#include <Glacier/ZSpatialEntity.h>
#include <Glacier/ZPathfinder.h>

#include "NavPower.h"

struct AnimationTraceEvent {
    uint64_t Order = 0;
    uint32_t NodeID = 0;
    bool IsBlend = false;
    uintptr_t FirstBuffer = 0;
    uintptr_t SecondBuffer = 0;
    uintptr_t OutputBuffer = 0;
    float Weight = 0.0f;
    uint32_t Operation = UINT32_MAX;
    bool InputsSwapped = false;
    std::vector<float> FirstAlpha;
    std::vector<float> SecondAlpha;
    std::vector<float> OutputAlpha;
};

class DebugMod : public IPluginInterface {
public:
    ~DebugMod() override;

    void Init() override;
    void OnEngineInitialized() override;
    void OnDrawMenu() override;
    void OnDrawUI(bool p_HasFocus) override;
    void OnDraw3D(IRenderer* p_Renderer) override;
    void OnDepthDraw3D(IRenderer* p_Renderer) override;

private:
    void OnFrameUpdate(const SGameUpdateEvent& p_UpdateEvent);
    static void CopyToClipboard(const std::string& p_String);

private:
    void DrawOptions(bool p_HasFocus);
    void DrawPositionBox(bool p_HasFocus);
    void DrawCurrentAnimationsWindow();

    void DrawReasoningGrid(IRenderer* p_Renderer);
    void DrawSoundConnectors(IRenderer* p_Renderer, float p_Alpha);
    void DrawNavMesh(IRenderer* p_Renderer);
    void DrawObstacles(IRenderer* p_Renderer);

    void GenerateReasoningGridVertices();
    void GenerateVerticesForSmallQuads();
    void GenerateVerticesForLargeQuads();
    void GenerateVerticesForQuadBorderLines();
    void GenerateVerticesForNeighborConnectionLines();

    void BuildNavMeshRenderData();

    std::map<NavPower::Binary::Area*, uint32_t> GetAreaPointerToIndexMap();

    // Functions are adapted from OBJ Loader plugin: https://github.com/Bly7/OBJ-Loader/blob/master/Source/OBJ_Loader.h
    static void VertexTriangluation(const std::vector<SVector3>& vertices, std::vector<unsigned short>& indices);
    static float AngleBetween(const SVector3& a, const SVector3& b);
    static SVector3 ProjectionOnto(const SVector3& a, const SVector3& b);
    static bool AreOnSameSide(const SVector3& p1, const SVector3& p2, const SVector3& a, const SVector3& b);
    static SVector3 ComputeTriangleNormal(const SVector3& t1, const SVector3& t2, const SVector3& t3);
    static bool IsInTriangle(
        const SVector3& point,
        const SVector3& triangle1,
        const SVector3& triangle2,
        const SVector3& triangle3
    );

    static const char* CompiledBehaviorTypeToString(ECompiledBehaviorType p_Type);

    DECLARE_PLUGIN_DETOUR(DebugMod, bool, OnLoadScene, ZEntitySceneContext*, SSceneInitParameters&);
    DECLARE_PLUGIN_DETOUR(DebugMod, void, OnClearScene, ZEntitySceneContext* th, bool p_FullyUnloadScene);

    DECLARE_PLUGIN_DETOUR(
        DebugMod,
        void,
        ZPFObstacleEntity_UpdateObstacle,
        ZPFObstacleEntity* th,
        uint32 nObstacleBlockageFlags,
        bool bEnabled,
        bool forceUpdate
    );

    DECLARE_PLUGIN_DETOUR(
        DebugMod,
        void,
        ZNodeAnimIOI_TransformTask_sampleAnimSource,
        ZNodeAnimIOI::TransformTask* th,
        MR::Network* network,
        NMP::DataBuffer* outputBuffer
    );

    DECLARE_PLUGIN_DETOUR(
        DebugMod,
        NMP::DataBuffer*,
        MR_NodeBlendBase_TransformTask_Run,
        MR::NodeBlendBase::TransformTask* th,
        MR::Network* network
    );

    DECLARE_PLUGIN_DETOUR(
        DebugMod,
        void,
        ZMorphemeNetworkInstance_UpdateNetworkFull,
        ZMorphemeNetworkInstance* th,
        float fDeltaTime,
        bool bIsOnMainThread,
        bool bPrintDebug
    );

private:
    bool m_ShowDebugWindow = false;
    bool m_ShowPositionsWindow = false;
    bool m_ShowCurrentAnimationsWindow = false;

    bool m_RenderPlayerHealth = false;
    bool m_RenderPlayerOutfitHitPoints = false;

    bool m_RenderActorBoxes = false;
    bool m_RenderActorNames = false;
    bool m_RenderActorRepoIds = false;
    bool m_RenderActorBehaviors = false;
    bool m_RenderActorHealth = false;
    bool m_RenderActorOutfitHitPoints = false;

    bool m_DrawReasoningGrid = false;
    bool m_ShowVisibility = false;
    bool m_ShowLayers = false;
    bool m_ShowIndices = false;
    bool m_DrawSoundConnectors = false;
    std::vector<Line> m_Lines;
    std::vector<Triangle> m_Triangles;

    bool m_DrawNavMesh = false;
    bool m_DrawPlannerAreas = true;
    bool m_DrawPlannerAreasSolid = true;
    bool m_ColorizeAreaUsageFlags = true;
    bool m_DrawObstacles = false;
    bool m_DrawDrawPlannerConnectivity = false;
    bool m_DrawAreaPenaltyMults = false;
    NavPower::NavMesh m_NavMesh;
    std::vector<uint8_t> m_NavpData;
    std::vector<NavPower::Area*> m_Areas;
    std::vector<std::vector<SVector3>> m_Vertices;
    std::vector<std::vector<uint16_t>> m_Indices;
    std::vector<Line> m_NavMeshLines;
    std::vector<Line> m_NavMeshConnectivityLines;
    std::unordered_map<IPFObstacleInternal*, uint64_t> m_ObstacleToEntityID;

    uint64_t m_SelectedAnimationActorID = 0;
    std::string m_AnimationActorInput = "Player";

    struct PlayingAnimation {
        std::string m_Name;
        ZRuntimeResourceID m_ResourceID;
    };

    using AnimationMap = std::unordered_map<uint32_t, PlayingAnimation>;

    struct AnimationRecord {
        double m_Time;
        bool m_Started;
        std::string m_NodeIDs;
        std::string m_Name;
        uint64_t m_Hash;
        double m_BoneContribution;
    };

    struct AnimationLog {
        bool m_Enabled = false;
        double m_StartedAt = 0.0;
        std::map<uint64_t, AnimationRecord> m_ActiveRecords;
        std::vector<AnimationRecord> m_Records;
    };

    std::unordered_map<uint64_t, AnimationLog> m_AnimationLogs;

    std::atomic<uint64_t> m_AnimationTraceOrder = 0;
    std::unordered_map<MR::Network*, std::vector<AnimationTraceEvent>> m_CurrentAnimationTrace;
    std::unordered_map<MR::Network*, std::vector<AnimationTraceEvent>> m_DisplayedAnimationTrace;
    std::unordered_map<MR::Network*, AnimationMap> m_CurrentAnimations;
    std::unordered_map<MR::Network*, AnimationMap> m_DisplayedAnimations;
    std::mutex m_AnimationsMutex;

    MR::Network* m_LastCompleteAnimationNetwork = nullptr;
    uint64_t m_LastCompleteAnimationActorID = 0;
    AnimationMap m_LastCompleteAnimations;
    std::map<uint32_t, double> m_LastCompleteContributors;
    double m_LastCompleteAnimationTime = -1.0;
};

DECLARE_ZHM_PLUGIN(DebugMod)
