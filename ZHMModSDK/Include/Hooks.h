#pragma once

#include "Common.h"
#include "Hook.h"

#include <Glacier/EUpdateMode.h>
#include <Glacier/Enums.h>
#include <Glacier/TArray.h>
#include <Glacier/THashMap.h>
#include <Glacier/ZDelegate.h>
#include <Glacier/ZMath.h>
#include <Glacier/ZLevelManager.h>
#include <Glacier/ZResource.h>
#include <Glacier/ZInventory.h>
#include <Glacier/SSaveGameMetaData.h>
#include <Glacier/ZMenuStructureNode.h>

#include <Windows.h>
#include <directx/d3d12.h>

#include "Scaleform.h"

class ZRenderDepthStencilView;
class ZRuntimeResourceID;
class ZActor;
class ZComponentCreateInfo;
class SGameUpdateEvent;
class ZGameLoopManager;
class ZKnowledge;
class ZActorManager;
class ZApplicationEngineWin32;
class ZEntityImpl;
class ZObjectRef;
class ZEntitySceneContext;
struct SSceneInitParameters;
class ZString;
class ZEntityRef;
class ZRenderDevice;
class ZRenderSwapChain;
class ZKeyboardWindows;
class ZRenderGraphNodeCamera;
class ZGameUIManagerEntity;
class ZGameStatsManager;
class ZRenderContext;
class ZRenderTraversalContext;
class ZSparseBitArray;
class ZRenderGraphNode;
class ZRenderDeviceContext;
class CLightTile;
class ZRoomManager;
class ZRoomEntity;
class ZDynamicObject;
class ZAchievementManagerSimple;
class SOnlineEvent;
class ZUpdateEventContainer;
class ZInputAction;
class ZEntityManager;
class ZHttpResultDynamicObject;
class ZTemplateEntityFactory;
class ZAspectEntityFactory;
class ZCppEntityFactory;
class ZUIControlEntityFactory;
class ZRenderMaterialEntityFactory;
class ZUIControlBlueprintFactory;
class ZCppEntityBlueprintFactory;
class IEntityFactory;
class ZEntityType;
class ZTemplateEntityBlueprintFactory;
struct STemplateEntityBlueprint;
class ZResourcePending;
class ZPlayerRegistry;
class ZHitman5;
class ZDynamicPageController;
class ZGameLobbyManagerEpic;
template <class>
class TEntityRef;
struct EOS_PlatformHandle;
struct EOS_Platform_Options;
class ZRenderTargetView;
class ZAsyncContext;
struct SHttpRequestBehavior;
class ZPFObstacleHandle;
enum EPFObstacleClient;
class ZPFObstacleEntity;
class ZFileOpener;
class ZUITextureManager;
class ZScaleformValue;
class ZOnlineManager;
class ZUITemplateCache;
class ZUIAsyncResourceBase;
class ZOnlineVersionConfig;
struct SExternalReferences;
enum class ESceneLoadingStage;
class ZSecuritySystemCameraManager;
class ZSecuritySystemCamera;
class ZExtendedCppEntityTypeInstaller;
class ZEngineAppCommon;
class ZItemSpawner;
class ZStashPointEntity;
class ZActorInventoryHandler;
class ZItemRepositoryKeyEntity;
class ZGlobalOutfitKit;
class ZClothBundleEntity;
class ZHM5ItemWeapon;
class IFirearm;
struct SHitInfo;
class IBaseCharacter;
class ZHitmanMorphemePostProcessor;
class ZHM5WeaponRecoilController;
class ZEvergreenCampaignManager;
class ZFreeCameraControlEditorStyleEntity;
struct SDestinationLocationInfo;
class ZSaveSlotManager;
class ZPlanningPageControllerEntity;
struct SMenuPageChangeRequest;
class ZScaleformMovie;
class ZDialogEventEntity;
struct SAudioMarkerData;
class ZDialogEventPlayer;

namespace bfx {
    class AreaHandle;
    struct PathSpec;
    struct PathCreationOptions;
    class PolylinePath;
}

class ZPFLocation;
class ZPFAsynchPathRequest;
class IPathModifier;
class ZMoveAnimProgram;
template <class T> class TRefCountPtr;

class ZHMSDK_API Hooks {
public:
    static Hook<void(ZActor*, ZComponentCreateInfo*)>* ZActor_ZActor;
    static Hook<bool(ZEntitySceneContext*, SSceneInitParameters& parameters)>* ZEntitySceneContext_LoadScene;
    static Hook<void(ZEntitySceneContext*, bool bFullyUnloadScene)>* ZEntitySceneContext_ClearScene;
    static Hook<void(ZEntitySceneContext*, bool bResetScene)>* ZEntitySceneContext_CreateScene;

    static Hook<void(
        ZUpdateEventContainer*, const ZDelegate<void(const SGameUpdateEvent&)>&, int, EUpdateMode
    )>* ZUpdateEventContainer_AddDelegate;

    static Hook<void(ZUpdateEventContainer*, const ZDelegate<void(const SGameUpdateEvent&)>&, int, EUpdateMode)>*
    ZUpdateEventContainer_RemoveDelegate;

    static Hook<bool(void*, void*)>* Engine_Init;
    static Hook<void(ZKnowledge*, EGameTension)>* ZKnowledge_SetGameTension;
    static Hook<bool(const ZString& optionName, bool defaultValue)>* GetApplicationOptionBool;
    static Hook<void(ZApplicationEngineWin32* th, bool activated)>* ZApplicationEngineWin32_OnMainWindowActivated;
    static Hook<LRESULT(ZApplicationEngineWin32*, HWND, UINT, WPARAM, LPARAM)>* ZApplicationEngineWin32_MainWindowProc;

    static Hook<bool(
        ZEntityRef entity, uint32_t propertyId, const ZObjectRef& value, bool invokeChangeHandlers
    )>* SetPropertyValue;

    static Hook<bool(ZEntityRef entity, uint32_t pinId, const ZObjectRef& data)>* SignalOutputPin;
    static Hook<bool(ZEntityRef entity, uint32_t pinId, const ZObjectRef& data)>* SignalInputPin;

    static Hook<HRESULT(
        IUnknown* pAdapter, D3D_FEATURE_LEVEL MinimumFeatureLevel, REFIID riid, void** ppDevice
    )>* D3D12CreateDevice;

    static Hook<HRESULT(REFIID riid, void** ppFactory)>* CreateDXGIFactory1;
    static Hook<bool(void*, void*)>* Check_SSL_Cert;

    static Hook<void(ZApplicationEngineWin32* th, const ZString& info, const ZString& details)>*
    ZApplicationEngineWin32_OnDebugInfo;

    static Hook<void(ZKeyboardWindows* th, bool a2)>* ZKeyboardWindows_Update;

    static Hook<void*(IPackageManager::SPartitionInfo* th, int32_t index, ZString partitionID, IPackageManager::EPartitionType type, int32_t patchLevel)>*
        IPackageManager_SPartitionInfo_SPartitionInfo;

    static Hook<void*(void** th)>* ZWwiseIOHookBlocking_InitPackageStreams;

    static Hook<void(ZGameLoopManager* th, const ZString& a2)>* ZGameLoopManager_ReleasePause;
    static Hook<bool(ZGameUIManagerEntity* th, EGameUIMenu menu, bool force)>* ZGameUIManagerEntity_TryOpenMenu;
    static Hook<void(ZGameStatsManager* th)>* ZGameStatsManager_SendAISignals01;
    static Hook<void(ZGameStatsManager* th)>* ZGameStatsManager_SendAISignals02;

    static Hook<void(ZAchievementManagerSimple* th, const SOnlineEvent& event)>*
    ZAchievementManagerSimple_OnEventReceived;

    static Hook<void(ZAchievementManagerSimple* th, uint32_t eventIndex, const ZDynamicObject& event)>*
    ZAchievementManagerSimple_OnEventSent;

    static Hook<bool(ZInputAction* th, int32_t controllerId)>* ZInputAction_Digital;
    static Hook<float(ZInputAction* th, int32_t controllerId)>* ZInputAction_Analog;

    static Hook<void(
        ZEntityManager* th, TArrayRef<ZEntityRef> aEntities, const SExternalReferences& externalRefs,
        bool bPrintTimings
    )>* ZEntityManager_DeleteEntities;

    static Hook<void(ZEntityManager* th, ZEntityRef* entity, void* a3)>* ZEntityManager_ActivateEntity;

    static Hook<void(
        void* dwContext, void* hInternet, void* param_3, int dwInternetStatus, void* param_5, int param_6
    )>* Http_WinHttpCallback;

    /**
     * Note that the buffer given here is before any HTTP response has been decompressed. If connecting to a server that
     * serves gzip-compressed responses, you will need to manually detect that and decompress it (such as by using
     * zlib).
     */
    static Hook<void(ZHttpResultDynamicObject* th)>* ZHttpResultDynamicObject_OnBufferReady;

    static Hook<ZTemplateEntityBlueprintFactory*(
        ZTemplateEntityBlueprintFactory* th, STemplateEntityBlueprint* pTemplateEntityBlueprint,
        ZResourcePending& ResourcePending
    )>* ZTemplateEntityBlueprintFactory_ZTemplateEntityBlueprintFactory;

    //static Hook<TEntityRef<ZHitman5>*(ZPlayerRegistry* th, TEntityRef<ZHitman5>* out)>* ZPlayerRegistry_GetLocalPlayer;

    static Hook<void(ZDynamicPageController* th, const ZDynamicObject& tplNode, const ZDynamicObject& context, std::function<void(ZDynamicObject&&)> onExpanded, std::function<void()> onFailed)>*
    ZDynamicPageController_Expand;

    static Hook<bool(ZDynamicPageController* th, const ZDynamicObject& actionObj, TSharedPointer<ZMenuStructureNode> pNode)>*
    ZDynamicPageController_HandleActionObject;

    //static Hook<void*(void* th, void* a2)>* ZLevelManagerStateCondition_ZLevelManagerStateCondition;
    static Hook<void*(void* th, void* a1)>* ZLoadingScreenVideo_ActivateLoadingScreen;
    static Hook<bool(void* th, void* a1)>* ZLoadingScreenVideo_StartNewVideo;
    static Hook<ZString*(ZOnlineVersionConfig* th, ZString* out)>* ZOnlineVersionConfig_GetConfigHost;
    static Hook<ZString*(ZOnlineVersionConfig* th, ZString* out)>* ZOnlineVersionConfig_GetConfigUrl;
    static Hook<EOS_PlatformHandle*(EOS_Platform_Options* Options)>* EOS_Platform_Create;

    static Hook<void(
        IEntityFactory* th, ZEntityType** pEntity, const SExternalReferences& externalRefs, uint8_t* unk0
    )>* IEntityFactory_ConfigureEntity;
    static Hook<void(
        ZTemplateEntityFactory* th, ZEntityType** pEntity, const SExternalReferences& externalRefs, uint8_t* unk0
    )>* ZTemplateEntityFactory_ConfigureEntity;
    static Hook<void(
        ZAspectEntityFactory* th, ZEntityType** pEntity, const SExternalReferences& externalRefs, uint8_t* unk0
    )>* ZAspectEntityFactory_ConfigureEntity;
    static Hook<void(
        ZCppEntityFactory* th, ZEntityType** pEntity, const SExternalReferences& externalRefs, uint8_t* unk0
    )>* ZCppEntityFactory_ConfigureEntity;
    static Hook<void(
        ZRenderMaterialEntityFactory* th, ZEntityType** pEntity, const SExternalReferences& externalRefs, uint8_t* unk0
    )>* ZRenderMaterialEntityFactory_ConfigureEntity;
    
    //static Hook<void(ZUIControlBlueprintFactory* th, ZEntityRef entity, void* a3)>* ZUIControlBlueprintFactory_DestroyEntity;
    //static Hook<void(ZRenderMaterialEntityFactory* th, ZEntityRef entity, void* a3)>* ZTemplateEntityBlueprintFactory_DestroyEntity;
    //static Hook<void(ZRenderMaterialEntityFactory* th, ZEntityRef entity, void* a3)>* ZRenderMaterialEntityBlueprintFactory_DestroyEntity;
    //static Hook<void(ZRenderMaterialEntityFactory* th, ZEntityRef entity, void* a3)>* ZExtendedCppEntityBlueprintFactory_DestroyEntity;
    //static Hook<void(ZRenderMaterialEntityFactory* th, ZEntityRef entity, void* a3)>* ZEntityBlueprintFactoryBase_DestroyEntity;
    //static Hook<void(ZCppEntityBlueprintFactory* th, ZEntityRef entity, void* a3)>* ZCppEntityBlueprintFactory_DestroyEntity;
    //static Hook<void(ZRenderMaterialEntityFactory* th, ZEntityRef entity, void* a3)>* ZCompositeEntityBlueprintFactoryBase_DestroyEntity;
    //static Hook<void(ZRenderMaterialEntityFactory* th, ZEntityRef entity, void* a3)>* ZBehaviorTreeEntityBlueprintFactory_DestroyEntity;
    //static Hook<void(ZRenderMaterialEntityFactory* th, ZEntityRef entity, void* a3)>* ZAudioSwitchBlueprintFactory_DestroyEntity;
    //static Hook<void(ZRenderMaterialEntityFactory* th, ZEntityRef entity, void* a3)>* ZAudioStateBlueprintFactory_DestroyEntity;
    //static Hook<void(ZRenderMaterialEntityFactory* th, ZEntityRef entity, void* a3)>* ZAspectEntityBlueprintFactory_DestroyEntity;
    static Hook<void(
        ZRenderContext* ctx, ZRenderTargetView** rtv, uint32_t a3, ZRenderDepthStencilView** dsv, uint32_t a5,
        bool bCaptureOnly
    )>* DrawScaleform;

    static Hook<void(
        ZRenderGraphNodeCamera* th, ZRenderGraphNode* pParent, ZRenderTraversalContext* pTraversalContext,
        ZRenderContext* pRenderContext, uint64_t a5
    )>* ZRenderGraphNodeCamera_Traverse;

    static Hook<void(
        CLightTile* th, ZRenderContext* pRenderContext, ZRenderDeviceContext* pDeviceContext, void* a4, void* a5,
        void* a6, void* a7, void* a8, void* a9, void* a10, void* a11, void* a12, void* a13, void* a14, int32_t a15,
        void* a16, const float4* vClearColor, bool bDisableLighting, bool bMergeDiffuse,
        int32_t nSelectedBoxReflectionId, bool bDisableBoxReflections, bool bEnableAtmosphericScatteringBackdrop,
        bool bIsBoxReflectionPass, int32_t a24
    )>* CLightTile_DispatchShadeDeferred;

    static Hook<void(ZRoomManager* th, ZRoomEntity* pRoom)>* ZRoomManager_UnregisterRoom;

    static Hook<void(
        ZRenderTraversalContext* pTraversalContext, uint32_t nSkipMask, const ZSparseBitArray& Nodes
    )>* ZRenderGraphTraversal_TraverseSimple;

    static Hook<void(
        const ZString& id, const ZString& locationId, const ZDynamicObject& extraGameChangedIds, int difficulty,
        const std::function<void(const ZDynamicObject&)>& onOk, const std::function<void(int)>& onError,
        ZAsyncContext* ctx, const SHttpRequestBehavior& behavior
    )>* ZUserChannelContractsProxyBase_GetForPlay2;

    static Hook<void(
        const ZDynamicObject& creationData, std::function<void(const ZDynamicObject&)> onOk,
        std::function<void(int)> onError, ZAsyncContext* ctx, const SHttpRequestBehavior& behavior
    )>* ZUserChannelContractsProxyBase_CreateFromParams;

    static Hook<void(
        const ZString& userId, const ZDynamicObject& values, const ZString& lastEventTicks, const ZString& clienttype,
        const ZString& lastPushDt, std::function<void(const ZDynamicObject&)> onOk, std::function<void(int)> onError,
        ZAsyncContext* ctx, const SHttpRequestBehavior& behavior
    )>* ZUserChannelEventsProxyBase_SaveAndSynchronizeEvents4;

    static Hook<ZPFObstacleHandle*(
        ZPathfinder* th,
        ZPFObstacleHandle* result,
        const SMatrix& mTransform,
        float4 vHalfSize,
        float32 fPenaltyMultiplier,
        uint32 nObstacleBlockageFlags,
        EPFObstacleClient eDebugObstacleClient
    )>* ZPathfinder_CreateObstacle;

    static Hook<void(ZPFObstacleEntity* th, uint32 nObstacleBlockageFlags, bool bEnabled, bool forceUpdate)>*
    ZPFObstacleEntity_UpdateObstacle;

    static Hook<bfx::PolylinePath*(
        const bfx::AreaHandle& startArea,
        const SVector3& startPos,
        const bfx::AreaHandle& goalArea,
        const SVector3& goalPos,
        const bfx::PathSpec& pathSpec,
        const bfx::PathCreationOptions& options
    )>* bfx_CreatePolylinePath_Internal;

    static Hook<bool(const bfx::AreaHandle& areaA, const bfx::AreaHandle& areaB)>* bfx_IsAreaReachableFromArea;

    static Hook<TRefCountPtr<ZPFAsynchPathRequest>*(
        ZPathfinder* th,
        TRefCountPtr<ZPFAsynchPathRequest>* result,
        const ZPFLocation& lFrom,
        const ZPFLocation& lTo,
        float32 fPathSharingPenalty,
        uint32 nObstacleBlockageFlags,
        float32 fMaxCost,
        bool bPostProcess,
        IPathModifier* pPathModifier
    )>* ZPathfinder_RequestPath;

    static Hook<void(ZMoveAnimProgram* th, const ZPFLocation& startLocation, const TArray<ZPFLocation>& waypoints)>*
    ZMoveAnimProgram_AsyncRequestPath;

    static Hook<bool(ZUIText* th, int32 nNameHash, ZString& sResult, int32_t& outMarkupResult)>* ZUIText_TryGetTextFromNameHash;

    static Hook<Scaleform::File*(ZFileOpener* th, const char* purl, int flags, int mode)>* ZFileOpener_OpenFile;

    static Hook<void(ZUITextureManager* th, const ZString& url, const ZScaleformValue& target)>*
    ZUITextureManager_AddRequest;

    static Hook<ZString*(ZOnlineManager* th, ZString* out, const ZString& resourceName)>*
    ZOnlineManager_GetOnlineResourcePath;

    static Hook<ZDynamicObject*(ZUITemplateCache* th, ZDynamicObject* out, ZUIAsyncResourceBase* resource)>*
    ZUITemplateCache_GetJson;

    static Hook<void(ZLevelManager* th, ZLevelManager::EGameState state)>* ZLevelManager_SetGameState;

    static Hook<void(ZEntitySceneContext* th, ESceneLoadingStage stage)>* ZEntitySceneContext_SetLoadingStage;

    static Hook<void(ZSecuritySystemCameraManager* th, bool bReactionSituations)>* ZSecuritySystemCameraManager_UpdateCameraState;
    static Hook<void(ZSecuritySystemCameraManager* th, const SGameUpdateEvent& updateEvent)>* ZSecuritySystemCameraManager_OnFrameUpdate;
    static Hook<void(ZSecuritySystemCamera* th, const SGameUpdateEvent& updateEvent)>* ZSecuritySystemCamera_FrameUpdate;

    static Hook<ZEntityRef*(
        ZEntityManager* th,
        ZEntityRef& result,
        const ZString& sDebugName,
        IEntityFactory* pEntityFactory,
        const ZEntityRef& logicalParent,
        uint64_t entityID,
        const SExternalReferences& externalRefs,
        bool unk0
    )>* ZEntityManager_NewUninitializedEntity;

    static Hook<void(
        ZEntityManager* th, const ZEntityRef& entityRef, const SExternalReferences& externalRefs
    )>* ZEntityManager_DeleteEntity;

    static Hook<bool(
        ZExtendedCppEntityTypeInstaller* th, ZResourcePending& ResourcePending
    )>* ZExtendedCppEntityTypeInstaller_Install;

    static Hook<void(ZResourceManager* th, ZResourceIndex index)>* ZResourceManager_UninstallResource;

    static Hook<void(
        Scaleform::GFx::AS3::MovieRoot* th,
        Scaleform::GFx::AS3::FlashUI::OutputMessageType type,
        const char* msg
    )>* Scaleform_GFx_AS3_MovieRoot_Output;

    static Hook<ZString*(ZEngineAppCommon* th, ZString& result)>* ZEngineAppCommon_GetBootScene;

    static Hook<void(ZLevelManager* th)>* ZLevelManager_StartGame;

    static Hook<void(ZItemSpawner* th)>* ZItemSpawner_RequestContentLoad;

    static Hook<ZCharacterSubcontrollerInventory::SCreateItem*(
        ZCharacterSubcontrollerInventory* th,
        ZRepositoryID& repId,
        const ZString& sOnlineInstanceId,
        const TArray<ZRepositoryID>& instanceModifiersToApply,
        ZCharacterSubcontrollerInventory::ECreateItemType createItemType
    )>* ZCharacterSubcontrollerInventory_CreateItem;

    static Hook<bool(
        ZActorInventoryHandler* th, ZRepositoryID& id
    )>* ZActorInventoryHandler_RequestItem;
    static Hook<void(
        ZActorInventoryHandler* th,
        TArray<TEntityRef<ZItemRepositoryKeyEntity>>& rInventoryKeys,
        TEntityRef<ZItemRepositoryKeyEntity>& rWeaponKey,
        TEntityRef<ZItemRepositoryKeyEntity>& rGrenadeKey
    )>* ZActorInventoryHandler_StartItemStreamIn;
    static Hook<TEntityRef<ZItemRepositoryKeyEntity>* (ZActor* th, TEntityRef<ZItemRepositoryKeyEntity>& result)>* ZActor_GetWeaponKey;

    static Hook<void(
        ZHitman5* th, TEntityRef<ZGlobalOutfitKit> rOutfitKit, int32_t nCharset, int32_t nVariation,
        bool bEnableOutfitModifiers, bool bIgnoreOutifChange
    )>* ZHitman5_SetOutfit;

    static Hook<void(
        ZActor* th, TEntityRef<ZGlobalOutfitKit> rOutfit, int32_t charset, int32_t variation, bool bNude
    )>* ZActor_SetOutfit;

    static Hook<TEntityRef<ZClothBundleEntity>*(
        TEntityRef<ZClothBundleEntity>& result,
        const SMatrix& mat,
        const ZRepositoryID& id,
        int32_t nOutfitVariation,
        int32_t nOutfitCharset,
        bool bSpawnedByHitman,
        bool bEnableOutfitModifiers
    )>* ZClothBundleEntity_CreateClothBundle;

    static Hook<void(IFirearm* th, int32_t nBullets)>* ZHM5ItemWeapon_SetBulletsInMagazine;

    static Hook<bool(IBaseCharacter* th, const SHitInfo& hitInfo)>* ZActor_YouGotHit;

    static Hook<void(
        ZHitmanMorphemePostProcessor* th,
        float fDeltaTime,
        const THashMap<int32_t, int32_t, TDefaultHashMapPolicy<int32_t>>& charboneMap,
        TArrayRef<int32_t> hierarchy
    )>* ZHitmanMorphemePostProcessor_UpdateWeaponRecoil;

    static Hook<void(
        ZHM5WeaponRecoilController* th,
        const TEntityRef<ZHM5ItemWeapon>& rWeapon
    )>* ZHM5WeaponRecoilController_RecoilWeapon;

    static Hook<bool(ZHM5ItemWeapon* th, bool bMayStartSound)>* ZHM5ItemWeapon_FireProjectiles;

    static Hook<bool(IFirearm* th)>* ZHM5ItemWeapon_IsFiring;

    static Hook<ZDynamicObject*(ZDynamicObject* th, const ZString& key, const ZDynamicObject& val)>* ZDynamicObject_Set_ZDynamicObject;

    static Hook<ZEvergreenCampaignManager* (ZEvergreenCampaignManager* th)>* ZEvergreenCampaignManager_OnGenerate;

    static Hook<void(ZFreeCameraControlEditorStyleEntity* th)>* ZFreeCameraControlEditorStyleEntity_UpdateMovementFromInput;

    static Hook<ZString* (
        ZFreeCameraControlEditorStyleEntity* th, ZString& result
        )>* ZFreeCameraControlEditorStyleEntity_GenerateActionBindingString;

    static Hook<const SDestinationLocationInfo*(
        IEvergreenTerritoryDefinition_EDestination eDestination
    )>* GetDestinationLocationInfo;

    static Hook<bool(
        ZSaveSlotManager* th, SSaveGameMetaData& metaData, TFnSaveStatusCallback* callback,
        TArrayRef<uint32_t> resourceIndices
    )>* ZSaveSlotManager_QuickSave;

    static Hook<void(
        ZPlanningPageControllerEntity* th, const SMenuPageChangeRequest& request
    )>* ZPlanningPageControllerEntity_OnPageOpened;

    static Hook<void(ZDialogEventEntity* th, const SAudioMarkerData& data)>* ZDialogEventEntity_OnWavFilenameMarker;

    static Hook<void(ZDialogEventPlayer* th, const SAudioMarkerData& data)>* ZDialogEventPlayer_OnMarker;
};