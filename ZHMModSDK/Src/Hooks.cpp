#include "Hooks.h"
#include "HookImpl.h"

#include <Glacier/ZEntity.h>

std::unordered_set<HookBase*>* HookRegistry::g_Hooks = nullptr;

DetourTrampoline* Trampolines::g_Trampolines = nullptr;
size_t Trampolines::g_TrampolineCount = 0;

PATTERN_HOOK(
    "\x40\x53\x48\x83\xEC\x00\x4C\x8B\xC9\xE8",
    "xxxxx?xxxx",
    ZActor_ZActor,
    void(ZActor* th, ZComponentCreateInfo* createInfo)
);

PATTERN_HOOK(
    "\x48\x8B\xC4\x48\x89\x48\x08\x41\x54\x41\x56\x41\x57",
    "xxxxxxxxxxxxx",
    ZEntitySceneContext_LoadScene,
    bool(ZEntitySceneContext* th, SSceneInitParameters& parameters)
);

PATTERN_HOOK(
    "\x48\x89\x5C\x24\x10\x48\x89\x74\x24\x18\x48\x89\x7C\x24\x20\x41\x56\x48\x83\xEC\x00\x8B\x05",
    "xxxxxxxxxxxxxxxxxxxx?xx",
    ZEntitySceneContext_ClearScene,
    void(ZEntitySceneContext*, bool bFullyUnloadScene)
);

PATTERN_HOOK(
    "\x40\x53\x57\x48\x83\xEC\x00\xFF\x05",
    "xxxxxx?xx",
    ZEntitySceneContext_CreateScene,
    void(ZEntitySceneContext*, bool bResetScene)
);

PATTERN_HOOK(
    "\x48\x89\x5C\x24\x10\x48\x89\x6C\x24\x18\x56\x57\x41\x56\x48\x83\xEC\x00\x41\x0F\xB6\xE9",
    "xxxxxxxxxxxxxxxxx?xxxx",
    ZUpdateEventContainer_AddDelegate,
    void(ZUpdateEventContainer* th, const ZDelegate<void(const SGameUpdateEvent&)>&, int, EUpdateMode)
);

PATTERN_HOOK(
    "\x48\x89\x5C\x24\x18\x55\x56\x57\x41\x54\x41\x55\x41\x56\x41\x57\x48\x83\xEC\x00\x48\x8D\x79\x50",
    "xxxxxxxxxxxxxxxxxxx?xxxx",
    ZUpdateEventContainer_RemoveDelegate,
    void(ZUpdateEventContainer* th, const ZDelegate<void(const SGameUpdateEvent&)>&, int, EUpdateMode)
);

// Look for ProfileWholeApplication string
PATTERN_HOOK(
    "\x48\x89\x54\x24\x10\x55\x56\x41\x54\x41\x56\x41\x57\x48\x8D\xAC\x24\xF0\xFB\xFF\xFF",
    "xxxxxxxxxxxxxxxxxxxxx",
    Engine_Init,
    bool(void*, void*)
);

PATTERN_HOOK(
    "\x40\x55\x57\x48\x83\xEC\x00\x8B\xEA",
    "xxxxxx?xx",
    ZKnowledge_SetGameTension,
    void(ZKnowledge*, EGameTension)
);

PATTERN_HOOK(
    "\x48\x89\x5C\x24\x08\x48\x89\x74\x24\x10\x57\x48\x83\xEC\x00\x0F\xB6\xF2\x48\x8B\xD9\xE8",
    "xxxxxxxxxxxxxx?xxxxxxx",
    GetApplicationOptionBool,
    bool(const ZString&, bool)
);

PATTERN_HOOK(
    "\x48\x89\x5C\x24\x08\x48\x89\x6C\x24\x18\x48\x89\x74\x24\x20\x57\x48\x83\xEC\x00\x0F\xB6\xF2",
    "xxxxxxxxxxxxxxxxxxx?xxx",
    ZApplicationEngineWin32_OnMainWindowActivated,
    void(ZApplicationEngineWin32*, bool)
);

// Look for DefWindowProcW import
PATTERN_HOOK(
    "\x48\x89\x5C\x24\x08\x48\x89\x54\x24\x10\x55\x56\x57\x41\x54\x41\x55\x41\x56\x41\x57\x48\x8D\x6C\x24\xE1",
    "xxxxxxxxxxxxxxxxxxxxxxxxxx",
    ZApplicationEngineWin32_MainWindowProc,
    LRESULT(ZApplicationEngineWin32*, HWND, UINT, WPARAM, LPARAM)
);

PATTERN_HOOK(
    "\x40\x55\x56\x41\x54\x41\x56\x41\x57\x48\x83\xEC\x00\x48\x8B\x29",
    "xxxxxxxxxxxx?xxx",
    SetPropertyValue,
    bool(ZEntityRef, uint32_t, const ZObjectRef&, bool)
);

PATTERN_HOOK(
    "\x48\x89\x6C\x24\x18\x56\x57\x41\x56\x48\x83\xEC\x00\x48\x8B\x31",
    "xxxxxxxxxxxx?xxx",
    SignalOutputPin,
    bool(ZEntityRef, uint32_t, const ZObjectRef&)
);

PATTERN_HOOK(
    "\x48\x89\x6C\x24\x20\x56\x41\x56\x41\x57\x48\x83\xEC\x00\x48\x8B\x29",
    "xxxxxxxxxxxxx?xxx",
    SignalInputPin,
    bool(ZEntityRef, uint32_t, const ZObjectRef&)
);

MODULE_HOOK(
    "d3d12.dll", "D3D12CreateDevice",
    D3D12CreateDevice,
    HRESULT(IUnknown* pAdapter, D3D_FEATURE_LEVEL MinimumFeatureLevel, REFIID riid, void** ppDevice)
);

MODULE_HOOK(
    "dxgi.dll", "CreateDXGIFactory1",
    CreateDXGIFactory1,
    HRESULT(REFIID riid, void** ppFactory)
);

PATTERN_HOOK(
    "\x48\x89\x54\x24\x10\x48\x89\x4C\x24\x08\x55\x53\x41\x57",
    "xxxxxxxxxxxxxx",
    Check_SSL_Cert,
    bool(void*, void*)
);

PATTERN_HOOK(
    "\x40\x53\x48\x83\xEC\x00\x41\xF7\x00\x00\x00\x00\x00\x48\x8D\x59\x08",
    "xxxxx?xxx????xxxx",
    ZApplicationEngineWin32_OnDebugInfo,
    void(ZApplicationEngineWin32* th, const ZString& info, const ZString& details)
);

// Look for method that uses ??_7ZKeyboardWindows@@6B@ and calls GetAsyncKeyState(161)
PATTERN_HOOK(
    "\x40\x53\x41\x54\x48\x83\xEC\x00\x48\x8B\xD9",
    "xxxxxxx?xxx",
    ZKeyboardWindows_Update,
    void(ZKeyboardWindows* th, bool a2)
);

PATTERN_RELATIVE_CALL_HOOK(
    "\xE8\x00\x00\x00\x00\x48\x8B\x8C\x24\xC0\x01\x00\x00",
    "x????xxxxxxxx",
    IPackageManager_SPartitionInfo_SPartitionInfo,
    void*(IPackageManager::SPartitionInfo* th, int32_t index, ZString partitionID, IPackageManager::EPartitionType type, int32_t patchLevel)
);

PATTERN_RELATIVE_CALL_HOOK(
    "\xE8\x00\x00\x00\x00\xEB\x00\x49\x8B\xDF\x83\x7D\x38",
    "x????x?xxxxxx",
    ZWwiseIOHookBlocking_InitPackageStreams,
    void*(void** th)
);

PATTERN_HOOK(
    "\x40\x55\x56\x48\x83\xEC\x00\x48\x8D\xB1\x20\x01\x00\x00",
    "xxxxxx?xxxxxxx",
    ZGameLoopManager_ReleasePause,
    void(ZGameLoopManager* th, const ZString& a2)
);

PATTERN_HOOK(
    "\x40\x56\x41\x55\x41\x56\x41\x57\x48\x83\xEC\x00\x4C\x8B\x49\x28",
    "xxxxxxxxxxx?xxxx",
    ZGameUIManagerEntity_TryOpenMenu,
    bool(ZGameUIManagerEntity* th, EGameUIMenu menu, bool force)
);

PATTERN_HOOK(
    "\x48\x89\x5C\x24\x08\x48\x89\x6C\x24\x10\x48\x89\x74\x24\x18\x48\x89\x7C\x24\x20\x41\x54\x41\x56\x41\x57\x48\x83\xEC\x00\x48\x8B\xF9\x48\x81\xC1",
    "xxxxxxxxxxxxxxxxxxxxxxxxxxxxx?xxxxxx",
    ZGameStatsManager_SendAISignals01,
    void(ZGameStatsManager* th)
);

PATTERN_HOOK(
    "\x48\x89\x5C\x24\x10\x48\x89\x74\x24\x18\x48\x89\x7C\x24\x20\x41\x56\x48\x83\xEC\x00\x48\x8B\xF9\x48\x81\xC1",
    "xxxxxxxxxxxxxxxxxxxx?xxxxxx",
    ZGameStatsManager_SendAISignals02,
    void(ZGameStatsManager* th)
);

// Look for AchievementTopOfTheClass string
PATTERN_HOOK(
    "\x48\x89\x5C\x24\x08\x55\x56\x57\x41\x54\x41\x55\x41\x56\x41\x57\x48\x8D\xAC\x24\x20\xFD\xFF\xFF",
    "xxxxxxxxxxxxxxxxxxxxxxxx",
    ZAchievementManagerSimple_OnEventReceived,
    void(ZAchievementManagerSimple* th, const SOnlineEvent& event)
);

PATTERN_VTABLE_HOOK(
    "\x48\x8D\x05\x00\x00\x00\x00\x48\x89\x07\x48\x8D\x55\x97",
    "xxx????xxxxxxx",
    7,
    ZAchievementManagerSimple_OnEventSent,
    void(ZAchievementManagerSimple* th, uint32_t eventIndex, const ZDynamicObject& event)
);

PATTERN_HOOK(
    "\x40\x53\x41\x56\x48\x83\xEC\x00\x8B\xDA",
    "xxxxxxx?xx",
    ZInputAction_Digital,
    bool(ZInputAction* th, int32_t controllerId)
);

PATTERN_HOOK(
    "\x48\x89\x5C\x24\x20\x41\x56\x48\x83\xEC\x00\x8B\xDA",
    "xxxxxxxxxx?xx",
    ZInputAction_Analog,
    float(ZInputAction* th, int32_t controllerId)
);

PATTERN_HOOK(
    "\x40\x56\x41\x54\x41\x57\x48\x83\xEC\x00\x80\x79\x48",
    "xxxxxxxxx?xxx",
    ZEntityManager_DeleteEntities,
    void(ZEntityManager* th, TArrayRef<ZEntityRef> aEntities, const SExternalReferences& externalRefs,
        bool bPrintTimings)
);

PATTERN_HOOK(
    "\x48\x89\x5C\x24\x10\x48\x89\x7C\x24\x18\x41\x56\x48\x83\xEC\x00\x80\x3D",
    "xxxxxxxxxxxxxxx?xx",
    ZEntityManager_ActivateEntity,
    void(ZEntityManager* th, ZEntityRef* entity, void* a3)
);

// Look for reference to WinHttpReceiveResponse method
PATTERN_HOOK(
    "\x48\x8B\xC4\x4C\x89\x40\x18\x55\x56\x57\x48\x8D\xA8\xA8\xFE\xFF\xFF",
    "xxxxxxxxxxxxxxxxx",
    Http_WinHttpCallback,
    void(void* dwContext, void* hInternet, void* param_3, int dwInternetStatus, void* param_5, int param_6)
);

// Function at ??_7ZHttpResultDynamicObject@@6B@ index 4
PATTERN_HOOK(
    "\x48\x89\x5C\x24\x08\x48\x89\x74\x24\x10\x57\x48\x83\xEC\x00\x80\x79\x50\x00\x48\x8B\xD9",
    "xxxxxxxxxxxxxx?xxx?xxx",
    ZHttpResultDynamicObject_OnBufferReady,
    void(ZHttpResultDynamicObject* th)
);

PATTERN_HOOK(
    "\x8B\x41\x08\x4C\x8B\xD2\x85\xC0\x78\x00\x8B\xD0\x48\x8B\x05\x00\x00\x00\x00\x48\xC1\xE2\x00\x48\x8B\x48\x08\x83\x7C\x0A\x20\x00\x75\x00\x48\x8B\x4C\x0A\x08\x49\x8B\xD2\x48\x8B\x01\x48\xFF\x60\x30",
    "xxxxxxxxx?xxxxx????xxx?xxxxxxxx?x?xxxxxxxxxxxxxxx",
    IEntityFactory_ConfigureEntity,
    void(IEntityFactory* th, ZEntityType** pEntity, const SExternalReferences& externalRefs, uint8_t* unk0)
);

PATTERN_VTABLE_HOOK(
    "\x48\x8D\x05\x00\x00\x00\x00\x48\x89\x01\x33\xDB\x48\x89\x59\x18",
    "xxx????xxxxxxxxx",
    6,
    ZTemplateEntityFactory_ConfigureEntity,
    void(ZTemplateEntityFactory* th, ZEntityType** pEntity, const SExternalReferences& externalRefs, uint8_t* unk0)
);

PATTERN_VTABLE_HOOK(
    "\x48\x8D\x05\x00\x00\x00\x00\x48\x89\x01\x49\xC7\xC6",
    "xxx????xxxxxx",
    6,
    ZAspectEntityFactory_ConfigureEntity,
    void(ZAspectEntityFactory* th, ZEntityType** pEntity, const SExternalReferences& externalRefs, uint8_t* unk0)
);

PATTERN_VTABLE_HOOK(
    "\x48\x8D\x05\x00\x00\x00\x00\x49\x89\x04\x24\x48\xB8",
    "xxx????xxxxxx",
    6,
    ZCppEntityFactory_ConfigureEntity,
    void(ZCppEntityFactory* th, ZEntityType** pEntity, const SExternalReferences& externalRefs, uint8_t* unk0)
);

PATTERN_VTABLE_HOOK(
    "\x48\x8D\x05\x00\x00\x00\x00\x49\x89\x06\x48\xB8\x00\x00\x00\x00\x00\x00\x00\x00\x49\x89\x46\x18",
    "xxx????xxxxx????????xxxx",
    6,
    ZRenderMaterialEntityFactory_ConfigureEntity,
    void(ZRenderMaterialEntityFactory* th, ZEntityType** pEntity, const SExternalReferences& externalRefs, uint8_t* unk0)
);

/*PATTERN_VTABLE_HOOK(
    "\x48\x8D\x05\x00\x00\x00\x00\x48\x89\x01\x48\x8D\x05\x00\x00\x00\x00\x48\x89\x79\x10",
    "xxx????xxxxxx????xxxx",
    7,
    ZCppEntityBlueprintFactory_DestroyEntity,
    void(ZCppEntityBlueprintFactory* th, ZEntityRef entity, void* a3)
);*/

PATTERN_HOOK(
    "\x4C\x89\x44\x24\x18\x48\x89\x54\x24\x10\x48\x89\x4C\x24\x08\x53\x55\x56\x57\x41\x54\x41\x55\x41\x56\x41\x57\x48\x83\xEC\x00\x41\x8B\x00",
    "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxx?xxx",
    ZTemplateEntityBlueprintFactory_ZTemplateEntityBlueprintFactory,
    ZTemplateEntityBlueprintFactory*(ZTemplateEntityBlueprintFactory* th, STemplateEntityBlueprint*
        pTemplateEntityBlueprint, ZResourcePending& ResourcePending)
);

/*
PATTERN_RELATIVE_CALL_HOOK(
    "\xE8\x00\x00\x00\x00\x48\x8B\x4C\x24\x38\x48\x85\xC9\x74\x00\x48\x81\xC1",
    "x????xxxxxxxxx?xxx",
    ZPlayerRegistry_GetLocalPlayer,
    TEntityRef<ZHitman5>*(ZPlayerRegistry* th, TEntityRef<ZHitman5>* out)
);
*/

PATTERN_HOOK(
    "\x40\x53\x56\x57\x41\x54\x41\x57\x48\x81\xEC\x00\x00\x00\x00\x48\x8D\x05",
    "xxxxxxxxxxx????xxx",
    ZDynamicPageController_Expand,
    void(ZDynamicPageController* th, const ZDynamicObject&, const ZDynamicObject&, std::function<void(ZDynamicObject&&)>, std::function<void()>)
);

PATTERN_HOOK(
    "\x40\x55\x57\x48\x8B\xEC\x48\x83\xEC\x00\x4C\x8B\x1A",
    "xxxxxxxxx?xxx",
    ZDynamicPageController_HandleActionObject,
    bool(ZDynamicPageController* th, const ZDynamicObject& actionObj, TSharedPointer<ZMenuStructureNode> pNode)
);

/*
PATTERN_HOOK(
    "\x40\x53\x48\x83\xEC\x00\x48\x8B\xD9\x48\x8D\x0D\x00\x00\x00\x00\xFF\x15\x00\x00\x00\x00\x48\x8B\xCB\xE8\x00\x00\x00\x00\x83\xBB\xE8\x00\x00\x00",
    "xxx????xxxxxxxxxxxxx????xxxxxx????xxxxxxxxxxx????xxx????x???????xxx????xxxxxxxxxxxxx????xxxxxxxxxx????xxx????x??xxx",
    ZLevelManagerStateCondition_ZLevelManagerStateCondition,
    void*(void* th, void* a2)
);
*/

PATTERN_HOOK(
    "\x48\x89\x5C\x24\x08\x48\x89\x74\x24\x10\x57\x48\x83\xEC\x00\x48\x8B\xF9\x0F\xB6\xDA\x48\x8D\x0D",
    "xxxxxxxxxxxxxx?xxxxxxxxx",
    ZLoadingScreenVideo_ActivateLoadingScreen,
    void*(void* th, void* a1)
);

PATTERN_HOOK(
    "\x40\x53\x48\x83\xEC\x00\x48\x8B\xD9\x48\x8D\x0D\x00\x00\x00\x00\xFF\x15\x00\x00\x00\x00\x48\x8B\xCB\xE8\x00\x00\x00\x00\x83\xBB\xE8\x00\x00\x00",
    "xxxxx?xxxxxx????xx????xxxx????xxxxxx",
    ZLoadingScreenVideo_StartNewVideo,
    bool(void* th, void* a1)
);

PATTERN_HOOK(
    "\x48\x89\x5C\x24\x00\x55\x48\x8D\x6C\x24\x00\x48\x81\xEC\x00\x00\x00\x00\x48\x8B\xDA\x48\x8D\x0D",
    "xxxx?xxxxx?xxx????xxxxxx",
    ZOnlineVersionConfig_GetConfigHost,
    ZString*(ZOnlineVersionConfig* th, ZString* out)
);

PATTERN_HOOK(
    "\x48\x89\x5C\x24\x00\x48\x89\x7C\x24\x00\x55\x48\x8D\x6C\x24\x00\x48\x81\xEC\x00\x00\x00\x00\x48\x8B\xDA\xC7\x44\x24",
    "xxxx?xxxx?xxxxx?xxx????xxxxxx",
    ZOnlineVersionConfig_GetConfigUrl,
    ZString*(ZOnlineVersionConfig* th, ZString* out)
);

MODULE_HOOK(
    "EOSSDK-Win64-Shipping.dll",
    "EOS_Platform_Create",
    EOS_Platform_Create,
    EOS_PlatformHandle*(EOS_Platform_Options* Options)
);

PATTERN_HOOK(
    "\x40\x55\x41\x54\x41\x55\x41\x56\x41\x57\x48\x81\xEC\x00\x00\x00\x00\x48\x8D\x6C\x24\x40\x0F\xB6\x05",
    "xxxxxxxxxxxxx????xxxxxxxx",
    DrawScaleform,
    void(ZRenderContext* ctx, ZRenderTargetView** rtv, uint32_t a3, ZRenderDepthStencilView** dsv, uint32_t a5, bool
        bCaptureOnly)
);

PATTERN_HOOK(
    "\x4C\x89\x44\x24\x18\x48\x89\x54\x24\x10\x56\x41\x54\x41\x55\x41\x56\x41\x57\xB8\x00\x00\x00\x00",
    "xxxxxxxxxxxxxxxxxxxx????",
    ZRenderGraphNodeCamera_Traverse,
    void(ZRenderGraphNodeCamera* th, ZRenderGraphNode* pParent, ZRenderTraversalContext* pTraversalContext,
        ZRenderContext* pRenderContext, uint64_t a5)
);

PATTERN_HOOK(
    "\x48\x8B\xC4\x48\x89\x48\x08\x55\x56\x41\x54\x41\x56\x48\x8D\xA8\x00\x00\x00\x00",
    "xxxxxxxxxxxxxxxx????",
    CLightTile_DispatchShadeDeferred,
    void(CLightTile* th, ZRenderContext* pRenderContext, ZRenderDeviceContext* pDeviceContext, void* a4, void* a5,
        void* a6, void* a7, void* a8, void* a9, void* a10, void* a11, void* a12, void* a13, void* a14, int32_t a15,
        void* a16, const float4* vClearColor, bool bDisableLighting, bool bMergeDiffuse,
        int32_t nSelectedBoxReflectionId, bool bDisableBoxReflections, bool bEnableAtmosphericScatteringBackdrop,
        bool bIsBoxReflectionPass, int32_t a24)
);

PATTERN_HOOK(
    "\x40\x53\x48\x83\xEC\x00\x4C\x8B\x49\x10\x48\x8B\xD9\x4D\x8B\xC1\x4D\x8B\xD1\x49\xC1\xE8\x00\x41\x80\xE0\x00\x74\x00\x41\x0F\xB6\xC1\x48\x8D\x0C\xC1",
    "xxxxx?xxxxxxxxxxxxxxxx?xxx?x?xxxxxxxx",
    ZRoomManager_UnregisterRoom,
    void(ZRoomManager* th, ZRoomEntity* pRoom)
);

PATTERN_HOOK(
    "\x48\x8B\xC4\x55\x48\x81\xEC\x70\x02\x00\x00\x48\x89\x58\x18",
    "xxxxxxxxxxxxxxx",
    ZRenderGraphTraversal_TraverseSimple,
    void(ZRenderTraversalContext* pTraversalContext, uint32_t nSkipMask, const ZSparseBitArray& Nodes)
);

PATTERN_HOOK(
    "\x48\x89\x5C\x24\x08\x48\x89\x74\x24\x10\x48\x89\x7C\x24\x18\x44\x89\x4C\x24\x20\x55\x41\x54\x41\x55\x41\x56\x41\x57\x48\x8D\xAC\x24\x20\xFD\xFF\xFF",
    "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx",
    ZUserChannelContractsProxyBase_GetForPlay2,
    void(const ZString& id, const ZString& locationId, const ZDynamicObject& extraGameChangedIds, int difficulty,
        const std::function<void(const ZDynamicObject&)>& onOk, const std::function<void(int)>& onError,
        ZAsyncContext* ctx, const SHttpRequestBehavior& behavior)
);

PATTERN_RELATIVE_CALL_HOOK(
    "\xE8\x00\x00\x00\x00\x48\x8B\x9C\x24\xF0\x00\x00\x00\x4C\x8D\x9C\x24\xE0\x00\x00\x00",
    "x????xxxxxxxxxxxxxxxx",
    ZUserChannelContractsProxyBase_CreateFromParams,
    void(const ZDynamicObject& creationData, std::function<void(const ZDynamicObject&)> onOk,
        std::function<void(int)> onError, ZAsyncContext* ctx, const SHttpRequestBehavior& behavior)
);

PATTERN_HOOK(
    "\x48\x89\x5C\x24\x08\x48\x89\x74\x24\x10\x48\x89\x7C\x24\x18\x55\x41\x54\x41\x55\x41\x56\x41\x57\x48\x8D\xAC\x24\x20\xFD\xFF\xFF",
    "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx",
    ZUserChannelEventsProxyBase_SaveAndSynchronizeEvents4,
    void(const ZString& userId, const ZDynamicObject& values, const ZString& lastEventTicks, const ZString& clienttype,
        const ZString& lastPushDt, std::function<void(const ZDynamicObject&)> onOk, std::function<void(int)> onError,
        ZAsyncContext* ctx, const SHttpRequestBehavior& behavior)
);

PATTERN_HOOK(
    "\x48\x89\x5C\x24\x18\x55\x56\x57\x41\x56\x41\x57\x48\x83\xEC\x00\x45\x33\xFF\x49\x8B\xF1",
    "xxxxxxxxxxxxxxx?xxxxxx",
    ZPathfinder_CreateObstacle,
    ZPFObstacleHandle* (ZPathfinder* th, ZPFObstacleHandle* result, const SMatrix& mTransform, float4 vHalfSize,
        float32 fPenaltyMultiplier, uint32 nObstacleBlockageFlags, EPFObstacleClient eDebugObstacleClient)
);

PATTERN_HOOK(
    "\x48\x8B\xC4\x48\x89\x58\x10\x48\x89\x70\x18\x48\x89\x78\x20\x55\x41\x56\x41\x57\x48\x8D\x68\xA1\x48\x81\xEC\x00\x00\x00\x00\x48\x8B\xD9",
    "xxxxxxxxxxxxxxxxxxxxxxxxxxx????xxx",
    ZPFObstacleEntity_UpdateObstacle,
    void(ZPFObstacleEntity* th, uint32 nObstacleBlockageFlags, bool bEnabled, bool forceUpdate)
);

PATTERN_HOOK(
    "\x48\x89\x5C\x24\x18\x55\x57\x41\x55\x41\x56\x41\x57\x48\x8D\x6C\x24\xD9\x48\x81\xEC\xE0\x00\x00\x00\x48\x8B\x05\x00\x00\x00\x00\x4D\x8B\xF1\x49\x8B\xD8\x4C\x8B\xFA\x48\x8B\xF9\x4C\x8B\x50\x10",
    "xxxxxxxxxxxxxxxxxxxxxxxxxxxx????xxxxxxxxxxxxxxxx",
    bfx_CreatePolylinePath_Internal,
    bfx::PolylinePath*(const bfx::AreaHandle& startArea, const SVector3& startPos, const bfx::AreaHandle& goalArea,
        const SVector3& goalPos, const bfx::PathSpec& pathSpec, const bfx::PathCreationOptions& options)
);

PATTERN_HOOK(
    "\x4C\x89\x44\x24\x18\x57\x48\x83\xEC\x30\x4C\x8B\x05\x00\x00\x00\x00\x48\x89\x5C\x24\x40\x48\x89\x74\x24\x58\x4C\x89\x74\x24\x28\x4C\x8B\xF1\x49\x8B\x78\x70\x4C\x89\x7C\x24\x20\x4C\x8B\xFA",
    "xxxxxxxxxxxxx????xxxxxxxxxxxxxxxxxxxxxxxxxxxxxx",
    bfx_IsAreaReachableFromArea,
    bool(const bfx::AreaHandle& areaA, const bfx::AreaHandle& areaB)
);

PATTERN_HOOK(
    "\x48\x89\x5C\x24\x10\x48\x89\x4C\x24\x08\x55\x56\x57\x41\x54\x41\x55\x41\x56\x41\x57\x48\x8D\x6C\x24\xF9\x48\x81\xEC\x90\x00\x00\x00\x45\x33\xFF\x49\x8B\xD9\x66\x44\x89",
    "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx",
    ZPathfinder_RequestPath,
    TRefCountPtr<ZPFAsynchPathRequest>*(ZPathfinder* th, TRefCountPtr<ZPFAsynchPathRequest>* result, const ZPFLocation& lFrom,
        const ZPFLocation& lTo, float32 fPathSharingPenalty, uint32 nObstacleBlockageFlags, float32 fMaxCost, bool bPostProcess,
        IPathModifier* pPathModifier)
);

PATTERN_HOOK(
    "\x40\x56\x57\x41\x56\x48\x81\xEC\x80\x00\x00\x00\x4C\x8B\xF1\x49\x8B\xF8\x48\x8B\xCA\x48\x8B\xF2\xE8",
    "xxxxxxxxxxxxxxxxxxxxxxxxx",
    ZMoveAnimProgram_AsyncRequestPath,
    void(ZMoveAnimProgram* th, const ZPFLocation& startLocation, const TArray<ZPFLocation>& waypoints)
);

PATTERN_HOOK(
    "\x48\x89\x5C\x24\x08\x48\x89\x6C\x24\x10\x48\x89\x74\x24\x18\x48\x89\x7C\x24\x20\x41\x54\x41\x56\x41\x57\x48\x83\xEC\x00\x48\x8D\x59\x28",
    "xxxxxxxxxxxxxxxxxxxxxxxxxxxxx?xxxx",
    ZUIText_TryGetTextFromNameHash,
    bool(ZUIText* th, int32 nNameHash, ZString& sResult, int32_t& outMarkupResult)
);

PATTERN_HOOK(
    "\x48\x8B\xC4\x48\x89\x50\x10\x55\x48\x8D\xA8\x00\x00\x00\x00\x48\x81\xEC\x00\x00\x00\x00\x48\x89\x58\x08\x48\x89\x70\x18\x48\xC7\xC6\xFF\xFF\xFF\xFF",
    "xxxxxxxxxxx????xxx????xxxxxxxxxxxxxxx",
    ZFileOpener_OpenFile,
    Scaleform::File*(ZFileOpener* th, const char* purl, int flags, int mode)
);

PATTERN_HOOK(
    "\x48\x89\x74\x24\x18\x55\x57\x41\x56\x48\x8B\xEC\x48\x83\xEC\x70\x4C\x8B\x89\x00\x00\x00\x00\x49\x8B\xF0\x48\x8B\xFA\x4C\x8B\xF1\x4D\x85\xC9",
    "xxxxxxxxxxxxxxxxxxx????xxxxxxxxxxxx",
    ZUITextureManager_AddRequest,
    void(ZUITextureManager* th, const ZString& url, const ZScaleformValue& target)
);

PATTERN_HOOK(
    "\x4C\x89\x44\x24\x18\x55\x53\x57\x41\x55\x41\x57\x48\x8D\x6C\x24\xF0\x48\x81\xEC\x00\x00\x00\x00\x48\x8B\x81\x00\x00\x00\x00\x48\x8B\xFA\x4C\x8B\xE9\x48\x8D\x54\x24\x20\x49\x8B\xC8",
    "xxxxxxxxxxxxxxxxxxxx????xxx????xxxxxxxxxxxxxx",
    ZOnlineManager_GetOnlineResourcePath,
    ZString*(ZOnlineManager* th, ZString* out, const ZString& resourceName)
);

PATTERN_HOOK(
    "\x4C\x89\x44\x24\x18\x53\x56\x57\x48\x83\xEC\x70\x49\x8B\x00\x48\x8B\xD9\x49\x8B\xC8",
    "xxxxxxxxxxxxxxxxxxxxx",
    ZUITemplateCache_GetJson,
    ZDynamicObject*(ZUITemplateCache* th, ZDynamicObject* out, ZUIAsyncResourceBase* resource)
);

PATTERN_HOOK(
    "\x48\x89\x5C\x24\x10\x57\x48\x83\xEC\x00\x48\x8B\xD9\x8B\xFA\x48\x8D\x4C\x24\x50",
    "xxxxxxxxx?xxxxxxxxxx",
    ZLevelManager_SetGameState,
    void(ZLevelManager* th, ZLevelManager::EGameState state)
);

PATTERN_HOOK(
    "\x89\x91\x78\x01\x00\x00\x83\xFA",
    "xxxxxxxx",
    ZEntitySceneContext_SetLoadingStage,
    void(ZEntitySceneContext* th, ESceneLoadingStage stage)
);

PATTERN_HOOK(
    "\x48\x8B\xC4\x88\x50\x10\x53",
    "xxxxxxx",
    ZSecuritySystemCameraManager_UpdateCameraState,
    void(ZSecuritySystemCameraManager* th, bool bReactionSituations)
);

PATTERN_HOOK(
    "\x48\x89\x4C\x24\x08\x55\x41\x56\x48\x8D\xAC\x24\x58\xEE\xFF\xFF",
    "xxxxxxxxxxxxxxxx",
    ZSecuritySystemCameraManager_OnFrameUpdate,
    void(ZSecuritySystemCameraManager* th, const SGameUpdateEvent& updateEvent)
);

PATTERN_HOOK(
    "\x40\x55\x41\x56\x48\x8D\x6C\x24\x88",
    "xxxxxxxxx",
    ZSecuritySystemCamera_FrameUpdate,
    void(ZSecuritySystemCamera* th, const SGameUpdateEvent& updateEvent)
);

PATTERN_HOOK(
    "\x4C\x89\x44\x24\x18\x53\x55\x56\x57\x41\x54\x41\x56\x48\x83\xEC\x00\x49\x8B\x01",
    "xxxxxxxxxxxxxxxx?xxx",
    ZEntityManager_NewUninitializedEntity,
    ZEntityRef* (
        ZEntityManager* th,
        ZEntityRef& result,
        const ZString& sDebugName,
        IEntityFactory* pEntityFactory,
        const ZEntityRef& logicalParent,
        uint64_t entityID,
        const SExternalReferences& externalRefs,
        bool unk0)
);

PATTERN_HOOK(
    "\x48\x89\x5C\x24\x08\x48\x89\x74\x24\x10\x57\x48\x83\xEC\x00\x48\x8B\xF1\x0F\x57\xC0\x48\xB8\x00\x00\x00\x00\x00\x00\x00\x00\x48\x8D\x4C\x24\x30",
    "xxxxxxxxxxxxxx?xxxxxxxx????????xxxxx",
    ZEntityManager_DeleteEntity,
    void(ZEntityManager* th, const ZEntityRef& entityRef, const SExternalReferences& externalRefs)
);

PATTERN_VTABLE_HOOK(
    "\x48\x8D\x05\x00\x00\x00\x00\x41\xB8\x00\x00\x00\x00\x48\x89\x05\x00\x00\x00\x00\x48\x8D\x3D\x00\x00\x00\x00\x48\x8B\x05\x00\x00\x00\x00\x48\x8D\x0D\x00\x00\x00\x00\x48\x8B\xD7\xFF\x90\xA0\x00\x00\x00\x48\x8B\x4B\x60\x48\x8D\x55\x20\x48\x89\x7D\x20\xE8\x00\x00\x00\x00\x48\x8D\x05\x00\x00\x00\x00\x41\xB8\x00\x00\x00\x00\x48\x89\x05\x00\x00\x00\x00\x48\x8D\x3D\x00\x00\x00\x00\x48\x8B\x05\x00\x00\x00\x00\x48\x8D\x0D\x00\x00\x00\x00\x48\x8B\xD7\xFF\x90\xA0\x00\x00\x00\x48\x8B\x4B\x60\x48\x8D\x55\x20\x48\x89\x7D\x20\xE8\x00\x00\x00\x00\x48\x8D\x05\x00\x00\x00\x00\x41\xB8\x00\x00\x00\x00\x48\x89\x05\x00\x00\x00\x00\x48\x8D\x3D\x00\x00\x00\x00\x48\x8B\x05\x00\x00\x00\x00\x48\x8D\x0D\x00\x00\x00\x00\x48\x8B\xD7\xFF\x90\xA0\x00\x00\x00\x48\x8B\x4B\x60\x48\x8D\x55\x20\x48\x89\x7D\x20\xE8\x00\x00\x00\x00\x48\x8D\x05\x00\x00\x00\x00\x41\xB8\x00\x00\x00\x00\x48\x89\x05\x00\x00\x00\x00\x48\x8D\x3D\x00\x00\x00\x00\x48\x8B\x05\x00\x00\x00\x00\x48\x8D\x0D\x00\x00\x00\x00\x48\x8B\xD7\xFF\x90\xA0\x00\x00\x00\x48\x8B\x4B\x60\x48\x8D\x55\x20\x48\x89\x7D\x20\xE8\x00\x00\x00\x00\x48\x8D\x3D",
    "xxx????xx????xxx????xxx????xxx????xxx????xxxxxxxxxxxxxxxxxxxxxx????xxx????xx????xxx????xxx????xxx????xxx????xxxxxxxxxxxxxxxxxxxxxx????xxx????xx????xxx????xxx????xxx????xxx????xxxxxxxxxxxxxxxxxxxxxx????xxx????xx????xxx????xxx????xxx????xxx????xxxxxxxxxxxxxxxxxxxxxx????xxx",
    7,
    ZExtendedCppEntityTypeInstaller_Install,
    bool(ZExtendedCppEntityTypeInstaller* th, ZResourcePending& ResourcePending)
);

PATTERN_HOOK(
    "\x89\x54\x24\x10\x57\x48\x83\xEC\x00\x48\x89\x5C\x24\x60",
    "xxxxxxxx?xxxxx",
    ZResourceManager_UninstallResource,
    void(ZResourceManager* th, ZResourceIndex index)
);

PATTERN_HOOK(
    "\x40\x53\x55\x48\x83\xEC\x00\x48\x89\x7C\x24\x20",
    "xxxxxx?xxxxx",
    Scaleform_GFx_AS3_MovieRoot_Output,
    void(Scaleform::GFx::AS3::MovieRoot* th, Scaleform::GFx::AS3::FlashUI::OutputMessageType type, const char* msg)
);

PATTERN_HOOK(
    "\x48\x89\x5C\x24\x08\x57\x48\x83\xEC\x00\x48\x8B\xDA\xC7\x44\x24\x20\x00\x00\x00\x00\x48\x8D\x05\x00\x00\x00\x00\x33\xD2\x48\x8D\x4C\x24\x20\x48\x89\x44\x24\x28\xE8\x00\x00\x00\x00\xF7\x44\x24\x20\x00\x00\x00\x00\x0F\xB6\xF8\x75\x00\x48\x8B\x4C\x24\x28\x48\x83\xC1\x00\xE8\x00\x00\x00\x00\x40\x84\xFF\x74\x00\x48\x8D\x05",
    "xxxxxxxxx?xxxxxxx????xxx????xxxxxxxxxxxxx????xxxx????xxxx?xxxxxxxx?x????xxxx?xxx",
    ZEngineAppCommon_GetBootScene,
    ZString*(ZEngineAppCommon* th, ZString& result)
);

PATTERN_HOOK(
    "\x48\x83\xEC\x00\x8B\x0D\x00\x00\x00\x00\xC7\x05",
    "xxx?xx????xx",
    ZLevelManager_StartGame,
    void(ZLevelManager* th)
);

PATTERN_HOOK(
    "\x40\x56\x48\x81\xEC\x00\x00\x00\x00\xF6\x81\x34\x01\x00\x00",
    "xxxxx????xxxxxx",
    ZItemSpawner_RequestContentLoad,
    void(ZItemSpawner* th)
);

PATTERN_HOOK(
    "\x48\x89\x5C\x24\x10\x48\x89\x74\x24\x18\x55\x57\x41\x54\x41\x56\x41\x57\x48\x8D\x6C\x24\xD1\x48\x81\xEC\x00\x00\x00\x00\x48\x8B\xF1",
    "xxxxxxxxxxxxxxxxxxxxxxxxxx????xxx",
    ZCharacterSubcontrollerInventory_CreateItem,
    ZCharacterSubcontrollerInventory::SCreateItem* (
        ZCharacterSubcontrollerInventory* th, ZRepositoryID& repId, const ZString& sOnlineInstanceId,
        const TArray<ZRepositoryID>& instanceModifiersToApply,
        ZCharacterSubcontrollerInventory::ECreateItemType createItemType)
);

PATTERN_HOOK(
    "\x48\x89\x5C\x24\x10\x55\x56\x57\x48\x8D\x6C\x24\xB9\x48\x81\xEC\x00\x00\x00\x00\x48\x8B\x41\x20",
    "xxxxxxxxxxxxxxxx????xxxx",
    ZActorInventoryHandler_RequestItem,
    bool(ZActorInventoryHandler* th, ZRepositoryID& id)
);

PATTERN_HOOK(
    "\x48\x89\x5C\x24\x08\x48\x89\x6C\x24\x10\x48\x89\x74\x24\x18\x57\x41\x56\x41\x57\x48\x83\xEC\x00\x33\xFF\x4D\x8B\xF1",
    "xxxxxxxxxxxxxxxxxxxxxxx?xxxxx",
    ZActorInventoryHandler_StartItemStreamIn,
    void(ZActorInventoryHandler* th, TArray<TEntityRef<ZItemRepositoryKeyEntity>>& rInventoryKeys,
        TEntityRef<ZItemRepositoryKeyEntity>& rWeaponKey, TEntityRef<ZItemRepositoryKeyEntity>& rGrenadeKey)
);

PATTERN_HOOK(
    "\x48\x89\x5C\x24\x08\x48\x89\x74\x24\x10\x57\x48\x83\xEC\x00\x48\x8B\x01\x48\x8B\xFA\x48\x8D\x54\x24\x20\x48\x8B\xF1",
    "xxxxxxxxxxxxxx?xxxxxxxxxxxxxx",
    ZActor_GetWeaponKey,
    TEntityRef<ZItemRepositoryKeyEntity>* (ZActor* th, TEntityRef<ZItemRepositoryKeyEntity>& result)
);

PATTERN_HOOK(
    "\x4C\x8B\xDC\x55\x56\x41\x54\x41\x56\x41\x57\x48\x83\xEC",
    "xxxxxxxxxxxxxx",
    ZHitman5_SetOutfit,
    void(ZHitman5* th, TEntityRef<ZGlobalOutfitKit> rOutfitKit, int nCharset, int nVariation,
        bool bEnableOutfitModifiers, bool bIgnoreOutifChange)
);

PATTERN_HOOK(
    "\x48\x89\x5C\x24\x10\x48\x89\x74\x24\x18\x48\x89\x7C\x24\x20\x55\x41\x56\x41\x57\x48\x8B\xEC\x48\x83\xEC\x00\x41\x8B\xF9",
    "xxxxxxxxxxxxxxxxxxxxxxxxxx?xxx",
    ZActor_SetOutfit,
    void(ZActor* th, TEntityRef<ZGlobalOutfitKit> rOutfit, int charset, int variation, bool bNude)
);

PATTERN_HOOK(
    "\x48\x89\x5C\x24\x10\x55\x56\x57\x41\x56\x41\x57\x48\x83\xEC\x00\x8B\x1D",
    "xxxxxxxxxxxxxxx?xx",
    ZClothBundleEntity_CreateClothBundle,
    TEntityRef<ZClothBundleEntity>* (TEntityRef<ZClothBundleEntity>& result, const SMatrix& mat, const ZRepositoryID& id,
        int32_t nOutfitVariation, int32_t nOutfitCharset, bool bSpawnedByHitman, bool bEnableOutfitModifiers)
);

PATTERN_HOOK(
    "\x48\x8B\xC1\x44\x8B\xC2\x48\x81\xC1",
    "xxxxxxxxx",
    ZHM5ItemWeapon_SetBulletsInMagazine,
    void(IFirearm* th, int32_t nBullets)
);

PATTERN_HOOK(
    "\x48\x89\x5C\x24\x08\x57\x48\x83\xEC\x00\x48\x8B\x99\x88\x11\x00\x00",
    "xxxxxxxxx?xxxxxxx",
    ZActor_YouGotHit,
    bool(IBaseCharacter* th, const SHitInfo& hitInfo)
);

PATTERN_HOOK(
    "\x48\x8B\xC4\x4C\x89\x48\x20\x4C\x89\x40\x18\xF3\x0F\x11\x48\x10",
    "xxxxxxxxxxxxxxxx",
    ZHitmanMorphemePostProcessor_UpdateWeaponRecoil,
    void(ZHitmanMorphemePostProcessor* th, float fDeltaTime,
        const THashMap<int32_t, int32_t, TDefaultHashMapPolicy<int32_t>>& charboneMap, TArrayRef<int32_t> hierarchy)
);

PATTERN_HOOK(
    "\x40\x53\x48\x83\xEC\x00\x48\x8B\xD9\x0F\x29\x74\x24\x50\x48\x8B\x4A\x08",
    "xxxxx?xxxxxxxxxxxx",
    ZHM5WeaponRecoilController_RecoilWeapon,
    void(ZHM5WeaponRecoilController* th, const TEntityRef<ZHM5ItemWeapon>& rWeapon)
);

PATTERN_HOOK(
    "\x88\x54\x24\x10\x55\x53\x56\x57\x41\x54\x41\x55\x41\x56\x41\x57\x48\x8D\xAC\x24\xC8\xFC\xFF\xFF",
    "xxxxxxxxxxxxxxxxxxxxxxxx",
    ZHM5ItemWeapon_FireProjectiles,
    bool(ZHM5ItemWeapon* th, bool bMayStartSound)
);

PATTERN_HOOK(
    "\x40\x53\x48\x83\xEC\x00\x48\x8B\x01\x48\x8B\xD9\xFF\x90\xE0\x01\x00\x00",
    "xxxxx?xxxxxxxxxxxx",
    ZHM5ItemWeapon_IsFiring,
    bool(IFirearm* th)
);

PATTERN_HOOK(
    "\x48\x89\x5C\x24\x10\x48\x89\x6C\x24\x18\x48\x89\x74\x24\x20\x41\x56\x48\x83\xEC\x00\x4C\x8B\x51\x08",
    "xxxxxxxxxxxxxxxxxxxx?xxxx",
    ZDynamicObject_Set_ZDynamicObject,
    ZDynamicObject*(ZDynamicObject* th, const ZString& key, const ZDynamicObject& val)
);

PATTERN_HOOK(
    "\x40\x57\x48\x83\xEC\x00\x48\x89\x74\x24\x68",
    "xxxxx?xxxxx",
    ZEvergreenCampaignManager_OnGenerate,
    ZEvergreenCampaignManager*(ZEvergreenCampaignManager* th)
);
PATTERN_HOOK(
    "\x48\x89\x6C\x24\x20\x56\x48\x83\xEC\x00\x48\x8B\xF1\x48\x89\x7C\x24\x78",
    "xxxxxxxxx?xxxxxxxx",
    ZFreeCameraControlEditorStyleEntity_UpdateMovementFromInput,
    void(ZFreeCameraControlEditorStyleEntity* th)
);

PATTERN_HOOK(
    "\x48\x89\x5C\x24\x08\x48\x89\x74\x24\x18\x48\x89\x7C\x24\x20\x48\x89\x54\x24\x10\x55\x41\x54\x41\x55\x41\x56\x41\x57\x48\x8D\x6C\x24\xC9\x48\x81\xEC\x00\x00\x00\x00\x33\xDB",
    "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx????xx",
    ZFreeCameraControlEditorStyleEntity_GenerateActionBindingString,
    ZString* (ZFreeCameraControlEditorStyleEntity* th, ZString& result)
);

//PATTERN_HOOK(
//    "\xE8\x00\x00\x00\x00\x48\x8D\x95\x00\x03\x00\x00",
//    "x????xxxxxxx",
//    ZInputTokenStream_ParseToken,
//    ZInputTokenStream::ZTokenData* (ZInputTokenStream* th, ZInputTokenStream::ZTokenData* result)
//);
//
//PATTERN_HOOK(
//    "\x48\x89\x5C\x24\x08\x48\x89\x6C\x24\x10\x48\x89\x74\x24\x18\x57\x41\x56\x41\x57\x48\x81\xEC\x00\x00\x00\x00\x8B\x42\x08",
//    "xxxxxxxxxxxxxxxxxxxxxxx????xxx",
//    ZInputActionManager_ParseAsignment,
//    bool(ZInputActionManager* th, ZInputTokenStream* pkStream)
//);

PATTERN_HOOK(
    "\x48\x8B\xC4\x89\x48\x08\x55\x41\x54\x48\x8D\xA8\x00\x00\x00\x00\x48\x81\xEC\x00\x00\x00\x00\x80\x3D\x00\x00\x00\x00\x00\x44\x8B\xE1\x48\x8D\x0D",
    "xxxxxxxxxxxx????xxx????xx????xxxxxxx",
    GetDestinationLocationInfo,
    const SDestinationLocationInfo*(IEvergreenTerritoryDefinition_EDestination eDestination)
);

PATTERN_HOOK(
    "\x48\x8B\xC4\x55\x41\x56\x48\x81\xEC\x00\x00\x00\x00\x48\x89\x58\x08", "xxxxxxxxx????xxxx",
    ZSaveSlotManager_QuickSave,
    bool(
        ZSaveSlotManager* th, SSaveGameMetaData& metaData, TFnSaveStatusCallback* callback,
        TArrayRef<uint32_t> resourceIndices
    )
);

PATTERN_HOOK(
    "\x48\x8B\xC4\x55\x53\x48\x8D\x68\xA8\x48\x81\xEC\x00\x00\x00\x00\x4C\x89\x60\xE0",
    "xxxxxxxxxxxx????xxxx",
    ZPlanningPageControllerEntity_OnPageOpened,
    void(ZPlanningPageControllerEntity* th, const SMenuPageChangeRequest& request)
);

PATTERN_HOOK(
    "\x40\x57\x48\x83\xEC\x00\x8B\x42\x0C",
    "xxxxx?xxx",
    ZDialogEventEntity_OnWavFilenameMarker,
    void(ZDialogEventEntity* th, const SAudioMarkerData& data)
);

PATTERN_VTABLE_HOOK(
    "\x48\x8D\x05\x00\x00\x00\x00\x48\x89\x41\x08\x48\x8D\x54\x24\x20",
    "xxx????xxxxxxxxx",
    3,
    ZDialogEventPlayer_OnMarker,
    void(ZDialogEventPlayer* th, const SAudioMarkerData& data)
);
