#pragma once

#include "Common.h"
#include <cstdint>

#include "Glacier/TMap.h"

class ZObjectRef;
class ZObjectPool;
class ZCollisionManager;
class ZResourceContainer;
class ZResourceManager;
class ZGameStatsManager;
class ZEntityManager;
class ZMemoryManager;
class ZGameLoopManager;
class ZTypeRegistry;
class ZGameTimeManager;
class ZHitman5Module;
class ZGameContext;
class ZActorManager;
class ZRenderManager;
class ZApplicationEngineWin32;
class ZGameUIManager;
class ZCameraManager;
class ZPlayerRegistry;
class ZHM5InputManager;
class ZLookAtTriggerManager;
class ZInteractionManager;
class ZMassImpulseCollisionChecker;
class ZMassImpulseCharacterExploder;
class ZBoolConditionListenerManager;
class ZSetpieceDistractionTables;
class ZSplashHintManager;
class ZDistanceConditionManager;
class ZContentKitManager;
class ZHM5ActionManager;
class ZBehaviorService;
struct SPrimitiveBufferData;
class IGameMode;
class IEngineMode;
class ZMenuResourceIndexOwner;
struct SRenderGraphNodeEntry;
class ZInputActionManager;
class ZSelectionForFreeCameraEditorStyleEntity;
template <typename T> class TArray;
template <typename T> class TEntityRef;
struct SD3D12ObjectPools;
class ZServerProxyRoute;
class ZString;
struct SReasoningGrid;
class ZGridManager;
class ZHM5GridManager;
class ZPathfinder;
class ZInputDeviceManager;
class ZPackageManagerBase;
class ZUIText;
class ZWorldInventory;
class ZTargetManager;
class ZRoomManager;
class ZUIMapTrackerManager;
class ZContractsManager;
class ZComponentManager;
class ZUIMapManager;
class ZKnowledgeService;
class ZOnlineManager;
class ZGameKeywordManager;
class ZRenderGraphManager;
class ZScaleformGFxManager;
class ZHttpManager;
class ZSharedSoundSensor;
class ZMutex;
class ZUIControlsManager;
class ZSubtitleManager;
class ZVoxelSpaceManager;

namespace bfx {
    class SystemInstance;
}

namespace Scaleform {
    class MemoryHeap;
}

namespace AI::Private {
    class ZAgentsStoreData;
}

namespace AIFramework::Private {
    template <typename TData> class TAgentsStore;
}

using ZProfileServerPageProxyBaseMap = TMap<ZString, ZServerProxyRoute*>;

class ZHMSDK_API Globals {
public:
    static ZGameLoopManager* GameLoopManager;
    static ZTypeRegistry** TypeRegistry;
    static ZGameTimeManager* GameTimeManager;
    static ZHitman5Module* Hitman5Module;
    static ZGameContext* GameContext;
    static ZActorManager* ActorManager;
    static uint16_t* NextActorId;
    static ZMemoryManager** MemoryManager;
    static ZRenderManager* RenderManager;
    static ZApplicationEngineWin32** ApplicationEngineWin32;
    static ZGameUIManager* GameUIManager;
    static ZEntityManager* EntityManager;
    static ZGameStatsManager* GameStatsManager;
    static ZCameraManager* CameraManager;
    static ZPlayerRegistry* PlayerRegistry;
    static ZHM5InputManager* InputManager;
    static ZResourceContainer** ResourceContainer;
    static ZResourceManager* ResourceManager;
    static ZCollisionManager** CollisionManager;
    static ZContentKitManager* ContentKitManager;
    static ZHM5ActionManager* HM5ActionManager;
    static ZBehaviorService* BehaviorService;
    static ZGridManager** GridManager;
    static ZHM5GridManager* HM5GridManager;
    static ZPathfinder* Pathfinder;
    static SReasoningGrid** ActiveGrid;
    static bfx::SystemInstance* NavPowerSystemInstance;
    static ZSharedSoundSensor** SharedSoundSensor;
    static SPrimitiveBufferData* PrimitiveBufferData;
    static IGameMode** GameMode;
    static IEngineMode** EngineMode;
    static ZMenuResourceIndexOwner** MenuResourceIndexOwner;
    static SRenderGraphNodeEntry** RenderGraphNodes;
    static ZLookAtTriggerManager* LookAtTriggerManager;
    static ZInteractionManager* InteractionManager;
    static ZMassImpulseCollisionChecker** MassImpulseCollisionChecker;
    static ZMassImpulseCharacterExploder** MassImpulseCharacterExploder;
    static ZBoolConditionListenerManager* BoolConditionListenerManager;
    static AIFramework::Private::TAgentsStore<AI::Private::ZAgentsStoreData>*** AgentsStore;
    static ZSetpieceDistractionTables*** SetpieceDistractionTables;
    static TEntityRef<ZSplashHintManager>* SplashHintManager;
    static ZDistanceConditionManager* DistanceConditionManager;
    static Scaleform::MemoryHeap** ScaleformGlobalHeap;
    static void* ScaleformMemoryFile_vtbl;
    static void* ZTemplateEntityFactory_vtbl;
    static void* ZAspectEntityFactory_vtbl;
    static void* ZCppEntityFactory_vtbl;
    static void* ZExtendedCppEntityFactory_vtbl;
    static void* ZUIControlEntityFactory_vtbl;
    static void* ZRenderMaterialEntityFactory_vtbl;
    static void* ZBehaviorTreeEntityFactory_vtbl;
    static void* ZAudioSwitchEntityFactory_vtbl;
    static void* ZAudioStateEntityFactory_vtbl;
    static void* ZTemplateEntityBlueprintFactory_vtbl;
    static void* ZAspectEntityBlueprintFactory_vtbl;
    static void* ZCppEntityBlueprintFactory_vtbl;
    static void* ZExtendedCppEntityBlueprintFactory_vtbl;
    static void* ZUIControlBlueprintFactory_vtbl;
    static void* ZRenderMaterialEntityBlueprintFactory_vtbl;
    static void* ZBehaviorTreeEntityBlueprintFactory_vtbl;
    static void* ZAudioSwitchBlueprintFactory_vtbl;
    static void* ZAudioStateBlueprintFactory_vtbl;
    static ZInputDeviceManager* InputDeviceManager;
    static ZInputActionManager* InputActionManager;
    static int* InputActionManager_BindMem;
    static int* InputActionManager_Seq;
    static TArray<TEntityRef<ZSelectionForFreeCameraEditorStyleEntity>>* Selections;
    static SD3D12ObjectPools** D3D12ObjectPools;
    static ZProfileServerPageProxyBaseMap* ZProfileServerPageProxyBase_m_aRouteMap;
    static ZObjectPool* Variant8BytePool;
    static ZObjectPool* Variant32BytePool;
    static ZPackageManagerBase** PackageManager;
    static ZUIText* UIText;
    static ZWorldInventory* WorldInventory;
    static uint32_t* WorldInventory_InvalidTicket;
    static ZTargetManager* TargetManager;
    static ZRoomManager** RoomManager;
    static ZUIMapTrackerManager* UIMapTrackerManager;
    static ZContractsManager* ContractsManager;
    static ZComponentManager** ComponentManager;
    static ZUIMapManager* UIMapManager;
    static ZKnowledgeService* KnowledgeService;
    static ZOnlineManager* OnlineManager;
    static ZGameKeywordManager* GameKeywordManager;
    static ZRenderGraphManager* RenderGraphManager;
    static ZScaleformGFxManager* ScaleformGFxManager;
    static ZHttpManager* HttpManager;
    static Scaleform::MemoryHeap** GlobalHeap;
    static ZMutex* ScaleformValueMutex;
    static ZUIControlsManager* UIControlsManager;
    static ZSubtitleManager* SubtitleManager;
    static void* Scaleform_GFx_ConstShapeWithStyles_vtbl;
    static void* Scaleform_Render_ShadowFilter_vtbl;
    static void* ZVideoPageControllerEntity_IDisplayControllerBase_vtbl;
    static void* ZDialogEventEntity_ISubtitledPlayer_vtbl;
    static void* ZDialogEventPlayer_ISubtitledPlayer_vtbl;
    static ZVoxelSpaceManager* VoxelSpaceManager;
};