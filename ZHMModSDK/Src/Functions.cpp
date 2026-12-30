#include "Functions.h"
#include "EngineFunctionImpl.h"

PATTERN_FUNCTION(
    "\x40\x53\x48\x83\xEC\x00\x48\x8B\x05\x00\x00\x00\x00\x4C\x8D\x81\x30\x04\x00\x00",
    "xxxxx?xxx????xxxxxxx",
    ZActor_OnOutfitChanged,
    void(ZActor*)
);

PATTERN_FUNCTION(
    "\x48\x89\x5C\x24\x10\x48\x89\x7C\x24\x18\x55\x48\x8D\x6C\x24\xA9\x48\x81\xEC\x00\x00\x00\x00\x48\x8D\x99\xE8\x02\x00\x00",
    "xxxxxxxxxxxxxxxxxxx????xxxxxxx",
    ZActor_ReviveActor,
    void(ZActor*)
);

PATTERN_FUNCTION(
    "\x48\x89\x5C\x24\x08\x48\x89\x74\x24\x10\x57\x48\x83\xEC\x00\x48\x8B\xF1\x0F\x57\xC0\x48\xB8\x00\x00\x00\x00\x00\x00\x00\x00\xB9",
    "xxxxxxxxxxxxxx?xxxxxxxx????????x",
    ZDynamicObject_ToString,
    void(ZDynamicObject*, ZString&)
);

PATTERN_FUNCTION(
    "\x48\x8B\xC4\x44\x88\x48\x20\x53",
    "xxxxxxxx",
    ZJsonDeserializer_Deserialize,
    ZDynamicObject*(ZDynamicObject& result, const char* pData, uint32_t nLength, bool bUnused, ZString sName)
);

PATTERN_FUNCTION(
    "\x48\x89\x4C\x24\x08\x53\x55\x48\x81\xEC\x00\x00\x00\x00\x48\x8B\x01\x0F\xB6\xDA",
    "xxxxxxxxxx????xxxxxx",
    ZHM5BaseCharacter_ActivateRagdoll,
    void(ZHM5BaseCharacter*, bool)
);

PATTERN_FUNCTION(
    "\x48\x8B\xC4\x48\x89\x48\x08\x55\x48\x8B\xEC",
    "xxxxxxxxxxx",
    ZHM5BaseCharacter_DeactivateRagdoll,
    void(ZHM5BaseCharacter*)
);

PATTERN_FUNCTION(
    "\x40\x53\x48\x83\xEC\x00\x48\x8B\x1D\x00\x00\x00\x00\x48\x85\xDB\x74\x00\x48\x8B\x03\x48\x8B\xCB\xFF\x50\x28\x84\xC0\x74\x00\x48\x8B\x03\x48\x8B\xCB\xFF\x50\x70\x83\xF8\x00\x75",
    "xxxxx?xxx????xxxx?xxxxxxxxxxxx?xxxxxxxxxxx?x",
    GetCurrentCamera,
    ZCameraEntity*()
);

/*
PATTERN_FUNCTION(
    "\x48\x89\x5C\x24\x08\x57\x48\x83\xEC\x00\xF7\x41\x6C\x00\x00\x00\x00\x48\x8B\xFA\x48\x8B\xD9\x74\x00\xE8\x00\x00\x00\x00\x0F\x10\x53\x20",
    "xxxxxxxxx?xxx????xxxxxxx?x????xxxx",
    ZSpatialEntity_WorldTransform,
    void(ZSpatialEntity* th, SMatrix* out)
);
*/

PATTERN_FUNCTION(
    "\x40\x55\x53\x56\x57\x41\x54\x41\x55\x41\x56\x41\x57\x48\x8D\xAC\x24\xF8\xFC\xFF\xFF",
    "xxxxxxxxxxxxxxxxxxxxx",
    ZEngineAppCommon_CreateFreeCameraAndControl,
    void(ZEngineAppCommon* th)
);

PATTERN_FUNCTION(
    "\x48\x89\x5C\x24\x18\x48\x89\x6C\x24\x20\x56\x57\x41\x54\x41\x55\x41\x56\x48\x83\xEC\x00\x48\x8D\x79\x08",
    "xxxxxxxxxxxxxxxxxxxxx?xxxx",
    ZCameraManager_GetActiveRenderDestinationEntity,
    TEntityRef<IRenderDestinationEntity>*(ZCameraManager* th, TEntityRef<IRenderDestinationEntity>* result)
);

PATTERN_FUNCTION(
    "\x48\x89\x5C\x24\x20\x41\x56\x48\x83\xEC\x00\x8B\xDA",
    "xxxxxxxxxx?xx",
    ZInputAction_Analog,
    float(ZInputAction* th, int32_t controllerId)
);

PATTERN_FUNCTION(
    "\x40\x53\x41\x56\x48\x83\xEC\x00\x8B\xDA",
    "xxxxxxx?xx",
    ZInputAction_Digital,
    bool(ZInputAction* th, int32_t controllerId)
);

/*
PATTERN_RELATIVE_FUNCTION(
    "\xE8\x00\x00\x00\x00\x48\x8B\x4C\x24\x38\x48\x85\xC9\x74\x00\x48\x81\xC1",
    "x????xxxxxxxxx?xxx",
    ZPlayerRegistry_GetLocalPlayer,
    TEntityRef<ZHitman5>*(ZPlayerRegistry* th, TEntityRef<ZHitman5>* out)
);
*/

PATTERN_FUNCTION(
    "\x48\x89\x5C\x24\x08\x57\x48\x83\xEC\x00\x48\x8B\x15\x00\x00\x00\x00\x4C\x8D\x05",
    "xxxxxxxxx?xxx????xxx",
    ZHM5InputManager_GetInputControlForLocalPlayer,
    ZHM5InputControl*(ZHM5InputManager* th)
);

PATTERN_FUNCTION(
    "\x89\x54\x24\x10\x57\x48\x83\xEC\x00\x48\x89\x5C\x24\x60",
    "xxxxxxxx?xxxxx",
    ZResourceManager_UninstallResource,
    void(ZResourceManager* th, ZResourceIndex index)
);

PATTERN_FUNCTION(
    "\x4C\x8B\xDC\x49\x89\x5B\x08\x49\x89\x6B\x10\x4D\x89\x43\x18",
    "xxxxxxxxxxxxxxx",
    ZEntityManager_NewEntity,
    ZEntityRef*(ZEntityManager* th, ZEntityRef& result, const ZString& sDebugName, IEntityFactory* pEntityFactory,
        const ZEntityRef& transformParent, const SExternalReferences& externalRefs, uint64_t entityId)
);

// Look for camAlign_ string, go to parent xref of function using said string: function called in if flag check.
PATTERN_FUNCTION(
    "\x48\x8B\xC4\x53\x48\x81\xEC\x00\x00\x00\x00\xF7\x41\x6C\x00\x00\x00\x00\x48\x8B\xD9\x0F\x84",
    "xxxxxxx????xxx????xxxxx",
    ZSpatialEntity_UpdateCachedWorldMat,
    void(const ZSpatialEntity* th)
);

PATTERN_FUNCTION(
    "\x48\x89\x5C\x24\x08\x48\x89\x74\x24\x10\x57\x48\x83\xEC\x00\x48\x8B\xF1\x0F\x57\xC0\x48\xB8\x00\x00\x00\x00\x00\x00\x00\x00\x48\x8D\x4C\x24\x30",
    "xxxxxxxxxxxxxx?xxxxxxxx????????xxxxx",
    ZEntityManager_DeleteEntity,
    void(ZEntityManager* th, const ZEntityRef& entityRef, const SExternalReferences& externalRefs)
);

PATTERN_FUNCTION(
    "\x4C\x8B\xDC\x55\x56\x41\x54\x41\x56\x41\x57\x48\x83\xEC",
    "xxxxxxxxxxxxxx",
    ZHitman5_SetOutfit,
    void(ZHitman5* th, TEntityRef<ZGlobalOutfitKit> rOutfitKit, int nCharset, int nVariation,
        bool bEnableOutfitModifiers, bool bIgnoreOutifChange)
);

PATTERN_FUNCTION(
    "\x48\x89\x5C\x24\x10\x48\x89\x74\x24\x18\x48\x89\x7C\x24\x20\x55\x41\x56\x41\x57\x48\x8B\xEC\x48\x83\xEC\x00\x41\x8B\xF9",
    "xxxxxxxxxxxxxxxxxxxxxxxxxx?xxx",
    ZActor_SetOutfit,
    void(ZActor* th, TEntityRef<ZGlobalOutfitKit> rOutfit, int charset, int variation, bool bNude)
);

PATTERN_FUNCTION(
    "\x40\x56\x48\x81\xEC\x00\x00\x00\x00\xF6\x81\x34\x01\x00\x00",
    "xxxxx????xxxxxx",
    ZItemSpawner_RequestContentLoad,
    void(ZItemSpawner* th)
);

PATTERN_FUNCTION(
    "\x48\x89\x5C\x24\x10\x48\x89\x74\x24\x18\x55\x57\x41\x54\x41\x56\x41\x57\x48\x8D\x6C\x24\xD1\x48\x81\xEC\x00\x00\x00\x00\x48\x8B\xF1",
    "xxxxxxxxxxxxxxxxxxxxxxxxxx????xxx",
    ZCharacterSubcontrollerInventory_CreateItem,
    ZCharacterSubcontrollerInventory::SCreateItem* (
        ZCharacterSubcontrollerInventory* th, const ZRepositoryID& repId, const ZString& sOnlineInstanceId,
        const TArray<ZRepositoryID>& instanceModifiersToApply,
        ZCharacterSubcontrollerInventory::ECreateItemType createItemType)
);

PATTERN_FUNCTION(
    "\x40\x57\x48\x83\xEC\x00\x48\x8B\x05\x00\x00\x00\x00\x48\x89\x5C\x24\x50",
    "xxxxx?xxx????xxxxx",
    ZResourceContainer_GetResourceReferences,
    void(ZResourceContainer* th, ZResourceIndex index, TArray<ZResourceIndex>& indices, TArray<unsigned char>& flags)
);

PATTERN_FUNCTION(
    "\x48\x89\x5C\x24\x08\x48\x89\x74\x24\x10\x57\x48\x83\xEC\x00\x8B\x81\xB0\x02\x00\x00",
    "xxxxxxxxxxxxxx?xxxxxx",
    ZHM5BaseCharacter_SendRequestToChildNetworks,
    void(ZHM5BaseCharacter* th, const ZString& request)
);

PATTERN_FUNCTION(
    "\x48\x89\x74\x24\x20\x57\x48\x83\xEC\x00\x0F\x57\xC0",
    "xxxxxxxxx?xxx",
    ZHM5Animator_ActivateRagdollToAnimationBlend,
    void(ZHM5Animator* th, float* time)
);

PATTERN_FUNCTION(
    "\x40\x55\x48\x83\xEC\x00\x48\x89\x5C\x24\x60",
    "xxxxx?xxxxx",
    ZHM5BaseCharacter_ActivatePoweredRagdoll,
    void(ZHM5BaseCharacter* th, float time, bool inMotion, bool upperBody, float a5, bool a6)
);

PATTERN_FUNCTION(
    "\x40\x57\x48\x83\xEC\x00\x80\xBC\x24\x90\x00\x00\x00",
    "xxxxx?xxxxxxx",
    ZRagdollHandler_ApplyImpulseOnRagdoll,
    void(ZRagdollHandler* th, const float4& position, const float4& impulse, uint32_t boneIndex, bool randomize)
);

PATTERN_FUNCTION(
    "\x48\x89\x6C\x24\x10\x48\x89\x74\x24\x18\x57\x48\x83\xEC\x00\x48\x8B\xFA\x41\xBB",
    "xxxxxxxxxxxxxx?xxxxx",
    ZInputTokenStream_ParseToken,
    ZInputTokenStream::ZTokenData*(ZInputTokenStream* th, ZInputTokenStream::ZTokenData* result)
);

PATTERN_FUNCTION(
    "\x48\x89\x5C\x24\x08\x48\x89\x6C\x24\x10\x48\x89\x74\x24\x18\x57\x41\x56\x41\x57\x48\x81\xEC\x00\x00\x00\x00\x8B\x42\x08",
    "xxxxxxxxxxxxxxxxxxxxxxx????xxx",
    ZInputActionManager_ParseAsignment,
    bool(ZInputActionManager* th, ZInputTokenStream* pkStream)
);

PATTERN_FUNCTION(
    "\x48\x89\x5C\x24\x10\x48\x89\x6C\x24\x18\x56\x57\x41\x56\x48\x83\xEC\x00\x48\x8B\x81\xE8\x02\x00\x00\x48\x8B\xE9\x48\x81\xC1\x00\x00\x00\x00\x45\x8B\xF1\x49\x8B\xF0\x48\x8B\xFA\xFF\x50\x58\x84\xC0\x74\x00\x0F\x57\xC0\x0F\x2F\x85\x28\x10\x00\x00\x72\x00\x48\x8B\x85\xE8\x02\x00\x00\x48\x8D\x8D\xE8\x02\x00\x00\xFF\x50\x60\x84\xC0\x74\x00\x48\x8B\x06\x4C\x8D\x4C\x24\x60",
    "xxxxxxxxxxxxxxxxx?xxxxxxxxxxxxx????xxxxxxxxxxxxxxx?xxxxxxxxxxx?xxxxxxxxxxxxxxxxxxxx?xxxxxxxx",
    ZActor_KillActor,
    void(ZActor* th, TEntityRef<IItem> rKillItem, TEntityRef<ZSetpieceEntity> rKillSetpiece, EDamageEvent eDamageEvent,
        EDeathBehavior eDeathBehavior)
);

PATTERN_FUNCTION(
    "\x48\x89\x5C\x24\x00\x57\x48\x83\xEC\x00\x48\x8B\xFA\x48\x8B\xD9\x4C\x8B\xC9",
    "xxxx?xxxx?xxxxxxxxx",
    ZConfigCommand_ExecuteCommand,
    void(const char* pCommandName, const char* argv)
);

PATTERN_FUNCTION(
    "\x48\x89\x5C\x24\x00\x57\x48\x83\xEC\x00\x8B\xF9\xE8",
    "xxxx?xxxx?xxx",
    ZConfigCommand_GetConfigCommand,
    ZConfigCommand*(uint32_t commandNameHash)
)

PATTERN_FUNCTION(
    "\x40\x53\x48\x83\xEC\x00\xE8\x00\x00\x00\x00\x48\x8B\xC8\xFF\x15\x00\x00\x00\x00\x48\x8D\x0D\x00\x00\x00\x00\xE8\x00\x00\x00\x00\x48\x8B\xD8\xE8\x00\x00\x00\x00\x48\x85\xC0\x75\x00\x0F\x1F\x00\xEB\x00\x48\x8B\xC8\xFF\x15\x00\x00\x00\x00\x48\x8B\xC3",
    "xxxxx?x????xxxxx????xxx????x????xxxx????xxxx?xxxx?xxxxx????xxx",
    ZConfigCommand_First,
    ZConfigCommand*()
);

PATTERN_FUNCTION(
    "\x48\x89\x5C\x24\x10\x48\x89\x6C\x24\x18\x48\x89\x74\x24\x20\x41\x56\x48\x83\xEC\x00\x4C\x8B\x51\x08",
    "xxxxxxxxxxxxxxxxxxxx?xxxx",
    ZDynamicObject_Set,
    ZDynamicObject*(ZDynamicObject* th, const ZString& p_Key, const ZDynamicObject& p_Value)
);

PATTERN_FUNCTION(
    "\x4C\x89\x44\x24\x18\x55\x53\x56\x57\x41\x54\x41\x55\x41\x56\x41\x57\x48\x8B\xEC\x48\x83\xEC\x00\x4C\x8B\xF1",
    "xxxxxxxxxxxxxxxxxxxxxxx?xxx",
    ZTemplateEntityFactory_ZTemplateEntityFactory,
    void(ZTemplateEntityFactory* th, STemplateEntityFactory* data, ZResourcePending& pending)
);

PATTERN_FUNCTION(
    "\x48\x89\x5C\x24\x08\x48\x89\x74\x24\x10\x48\x89\x7C\x24\x20\x4C\x89\x44\x24\x18\x55\x41\x54\x41\x55\x41\x56\x41\x57\x48\x81\xEC",
    "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx",
    ZResourceContainer_AddResourceInternal,
    void(ZResourceContainer* th, ZResourceIndex& out, const ZRuntimeResourceID rid)
);

PATTERN_FUNCTION(
    "\x48\x89\x5C\x24\x08\x48\x89\x6C\x24\x10\x48\x89\x74\x24\x18\x57\x48\x83\xEC\x00\x33\xED\x48\x8D\x05\x00\x00\x00\x00\x89\x69\x08",
    "xxxxxxxxxxxxxxxxxxx?xxxxx????xxx",
    ZResourceReader_ZResourceReader,
    void(ZResourceReader* th, const ZResourceIndex& index, ZResourceDataPtr pData, uint32_t dataSize)
);

PATTERN_FUNCTION(
    "\x48\x89\x5C\x24\x08\x57\x48\x83\xEC\x00\x48\x8D\x05\x00\x00\x00\x00\x48\x8B\xD9\x48\x89\x01\x8B\xFA\x48\x83\xC1\x00\xE8\x00\x00\x00\x00\x48\x8D\x4B\x28\xE8\x00\x00\x00\x00\x48\x8B\x4B\x18",
    "xxxxxxxxx?xxx????xxxxxxxxxxx?x????xxxxx????xxxx",
	ZResourceReader_Dtor,
	void(ZResourceReader* th)
);

PATTERN_VTABLE_FUNCTION(
    "\x48\x8D\x05\x00\x00\x00\x00\x41\xB8\x00\x00\x00\x00\x48\x89\x05\x00\x00\x00\x00\x48\x8D\x3D\x00\x00\x00\x00\x48\x8B\x05\x00\x00\x00\x00\x48\x8D\x0D\x00\x00\x00\x00\x48\x8B\xD7\xFF\x90\xA0\x00\x00\x00\x48\x8B\x0D",
    "xxx????xx????xxx????xxx????xxx????xxx????xxxxxxxxxxxx",
    7,
    ZTemplateInstaller_Install,
    bool(ZTemplateInstaller* th, ZResourcePending* ResourcePending)
);

PATTERN_VTABLE_FUNCTION(
    "\x48\x8D\x05\x00\x00\x00\x00\x41\xB8\x00\x00\x00\x00\x48\x89\x05\x00\x00\x00\x00\x48\x8D\x3D\x00\x00\x00\x00\x48\x8B\x05\x00\x00\x00\x00\x48\x8D\x0D\x00\x00\x00\x00\x48\x8B\xD7\xFF\x90\xA0\x00\x00\x00\x48\x8B\x4B\x60\x48\x8D\x55\x20\x48\x89\x7D\x20\xE8\x00\x00\x00\x00\x48\x8D\x05\x00\x00\x00\x00\x41\xB8\x00\x00\x00\x00\x48\x89\x05\x00\x00\x00\x00\x48\x8D\x3D\x00\x00\x00\x00\x48\x8B\x05\x00\x00\x00\x00\x48\x8D\x0D\x00\x00\x00\x00\x48\x8B\xD7\xFF\x90\xA0\x00\x00\x00\x48\x8B\x4B\x60\x48\x8D\x55\x20\x48\x89\x7D\x20\xE8\x00\x00\x00\x00\x66\x0F\x6F\x05\x00\x00\x00\x00\x48\x8D\x05\x00\x00\x00\x00\x48\x89\x05",
    "xxx????xx????xxx????xxx????xxx????xxx????xxxxxxxxxxxxxxxxxxxxxx????xxx????xx????xxx????xxx????xxx????xxx????xxxxxxxxxxxxxxxxxxxxxx????xxxx????xxx????xxx",
    7,
    ZTemplateBlueprintInstaller_Install,
    bool(ZTemplateBlueprintInstaller* th, ZResourcePending* ResourcePending)
);

PATTERN_FUNCTION(
    "\x48\x89\x5C\x24\x10\x48\x89\x74\x24\x18\x57\x48\x83\xEC\x00\x48\x8B\x41\x08\x8B\xF2",
    "xxxxxxxxxxxxxx?xxxxxx",
    ZEntityImpl_EnsureUniqueType,
    ZEntityType* (ZEntityImpl* th, uint32_t nUniqueMapMask)
);

PATTERN_FUNCTION(
    "\x48\x89\x5C\x24\x08\x48\x89\x54\x24\x10\x57\x48\x83\xEC\x00\x4C\x8B\x51\x48",
    "xxxxxxxxxxxxxx?xxxx",
    ZResourceContainer_AddResourceReferenceInternal,
    void(ZResourceContainer* th, ZRuntimeResourceID rid, SResourceReferenceFlags flags)
);

PATTERN_FUNCTION(
    "\x48\x8B\xC4\x57\x48\x81\xEC\x00\x00\x00\x00\x48\x89\x58\x10\x4C\x89\x60\xF0",
    "xxxxxxx????xxxxxxxx",
    ZResourceContainer_AcquireResourceReferences,
    void(ZResourceContainer* th, ZResourceIndex index)
);

PATTERN_FUNCTION(
    "\x48\x89\x5C\x24\x18\x48\x89\x6C\x24\x20\x56\x48\x83\xEC\x00\x48\x8B\xF1\xE8",
    "xxxxxxxxxxxxxx?xxxx",
    ZString_ZImpl_Free,
    void(ZString::ZImpl* th)
);

PATTERN_FUNCTION(
    "\x48\x89\x5C\x24\x08\x48\x89\x6C\x24\x10\x48\x89\x74\x24\x20\x57\x41\x56\x41\x57\x48\x83\xEC\x00\x8B\xEA",
    "xxxxxxxxxxxxxxxxxxxxxxx?xx",
    ZStringCollection_Allocate,
    ZString::ZImpl* (const char* buf, size_t size)
);

PATTERN_FUNCTION(
    "\x48\x89\x5C\x24\x10\x55\x56\x57\x48\x8D\x6C\x24\xB9\x48\x81\xEC\x00\x00\x00\x00\x48\x8B\x41\x20",
    "xxxxxxxxxxxxxxxx????xxxx",
    ZActorInventoryHandler_RequestItem,
    bool(ZActorInventoryHandler* th, const ZRepositoryID& id)
);

PATTERN_FUNCTION(
    "\x48\x89\x5C\x24\x18\x48\x89\x6C\x24\x20\x56\x48\x83\xEC\x00\x4C\x8B\x49\x60",
    "xxxxxxxxxxxxxx?xxxx",
    ZActorInventoryHandler_ItemAddToInventory,
    bool(ZActorInventoryHandler* th, const TEntityRef<IItem>& rItem)
);

PATTERN_FUNCTION(
    "\x48\x89\x5C\x24\x18\x56\x57\x41\x57\x48\x83\xEC\x00\x80\x7C\x24\x78",
    "xxxxxxxxxxxx?xxxx",
    ZActorInventoryHandler_ItemPickup,
    bool(ZActorInventoryHandler* th, const TEntityRef<IItem>& rItem, EAttachLocation eLocation, EGameTension eMaxTension,
        bool bLeftHand, bool bMainWeapon, bool bGiveItem)
);

PATTERN_FUNCTION(
    "\x40\x53\x56\x57\x48\x83\xEC\x00\x48\x8B\xD9\x33\xFF",
    "xxxxxxx?xxxxx",
    ZActorInventoryHandler_UpdateAfterAttachChange,
    void(ZActorInventoryHandler* th)
);

PATTERN_FUNCTION(
    "\x40\x57\x41\x57\x48\x83\xEC\x00\x48\x8B\x51\x18",
    "xxxxxxx?xxxx",
    ZActorInventoryHandler_FinalizePendingItems,
    void(ZActorInventoryHandler* th)
);

PATTERN_FUNCTION(
    "\x48\x89\x5C\x24\x10\x48\x89\x74\x24\x18\x57\x48\x83\xEC\x00\x48\x8B\x02\x4C\x8B\xD1",
    "xxxxxxxxxxxxxx?xxxxxx",
    ZEntityManager_GenerateDynamicObjectID,
    uint64_t(ZEntityManager* th, ZEntityRef& entityRef, EDynamicEntityType dynamicEntityType, uint8 flags)
);

PATTERN_FUNCTION(
    "\x48\x89\x5C\x24\x10\x57\x48\x83\xEC\x00\x49\x63\xC0",
    "xxxxxxxxx?xxx",
    ZEntityManager_GenerateDynamicObjectID2,
    uint64_t(ZEntityManager* th, uint64_t baseID, EDynamicEntityType dynamicEntityType)
);

PATTERN_FUNCTION(
    "\x4C\x8B\xDC\x49\x89\x6B\x08",
    "xxxxxxx",
    ZWorldInventory_RequestNewItem,
    uint32(ZWorldInventory* th, const ZRepositoryID& repId, ZDelegate<void(uint32_t, TEntityRef<IItemBase>)> callback,
        uint64_t entityID, bool bLoading, const ZEntityRef& rParentSpatial, const ZEntityRef& rCreator)
);

PATTERN_FUNCTION(
    "\x48\x8B\xC4\x41\x54\x48\x83\xEC\x00\x48\x89\x58\x18",
    "xxxxxxxx?xxxx",
    ZWorldInventory_DestroyItem,
    void(ZWorldInventory* th, TEntityRef<IItemBase> rItemInc)
);

PATTERN_FUNCTION(
    "\x40\x55\x53\x41\x54\x41\x56\x48\x8B\xEC\x48\x83\xEC\x00\x4C\x8D\x81\x18\x58\x07\x00",
    "xxxxxxxxxxxxx?xxxxxxx",
    ZSituationManager_RemoveSituation,
    void(ZSituationManager* th, const TEntityRef<ISituation>& rSituation)
);

PATTERN_FUNCTION(
    "\x40\x53\x56\x41\x54\x41\x55\x41\x57\x48\x83\xEC\x00\x48\x8B\x84\x24\x80\x00\x00\x00",
    "xxxxxxxxxxxx?xxxxxxxx",
    ZResourceManager_GetResourceIndex,
    ZResourceIndex* (ZResourceManager* th, ZResourceIndex& result, const ZRuntimeResourceID& ridResource,
        int32_t nPriority, bool& bOutStartLoading)
);

PATTERN_RELATIVE_FUNCTION(
    "\xE8\x00\x00\x00\x00\x84\xC0\x74\x00\x8B\xD7\x48\x8B\xCB\xE8\x00\x00\x00\x00\xB0",
    "x????xxx?xxxxxx????x",
    ZResourceContainer_UnmountPackages,
    bool(ZResourceContainer* th, uint8 packageId)
);

PATTERN_FUNCTION(
    "\x48\x89\x5C\x24\x08\x48\x89\x6C\x24\x10\x48\x89\x74\x24\x18\x48\x89\x7C\x24\x20\x41\x56\x48\x83\xEC\x00\x48\x8B\xEA\x48\x8B\xF1\x33\xDB",
    "xxxxxxxxxxxxxxxxxxxxxxxxx?xxxxxxxx",
    ZRoomManager_GetRoomFromPoint,
    uint16(ZRoomManager* th, const float4& vPointWS)
);

PATTERN_FUNCTION(
    "\x40\x55\x56\x41\x57\x48\x8D\x6C\x24\xB9\x48\x81\xEC\x00\x00\x00\x00\x45\x33\xFF",
    "xxxxxxxxxxxxx????xxx",
    ZStashPointEntity_RequestContentLoad,
    void(ZStashPointEntity* th)
);

PATTERN_FUNCTION(
    "\x48\x89\x5C\x24\x10\x57\x48\x83\xEC\x00\x48\x8B\xDA\x48\x8B\xF9\xB2",
    "xxxxxxxxx?xxxxxxx",
    ZStashPointEntity_SpawnOutfit,
    void(ZStashPointEntity* th, const ZRepositoryID& id)
);

PATTERN_FUNCTION(
    "\x48\x89\x6C\x24\x20\x56\x41\x56\x41\x57\x48\x81\xEC\x00\x00\x00\x00\x48\x8B\x05",
    "xxxxxxxxxxxxx????xxx",
    ZStashPointEntity_SpawnItem,
    uint32_t(ZStashPointEntity* th, const ZRepositoryID& repId, const TArray<ZRepositoryID>& instanceModifiersToApply, bool isContainerItem)
);

PATTERN_FUNCTION(
    "\x48\x89\x5C\x24\x08\x48\x89\x74\x24\x10\x57\x48\x83\xEC\x00\x0F\xB6\xF2\x48\x8B\xD9\xE8",
    "xxxxxxxxxxxxxx?xxxxxxx",
    GetApplicationOptionBool,
    bool(const ZString&, bool)
);

PATTERN_FUNCTION(
    "\x48\x89\x5C\x24\x08\x57\x48\x83\xEC\x00\x48\x8B\x1D\x00\x00\x00\x00\x48\x8B\xF9\x48\x8B\x5B\x70\x48\x85\xDB\x74\x00\x48\x8B\xCB\xFF\x15\x00\x00\x00\x00\x48\x8B\x07\x48\x85\xC0\x74\x00\x48\x8B\x08",
    "xxxxxxxxx?xxx????xxxxxxxxxxx?xxxxx????xxxxxxx?xxx",
    AreaHandle_GetAreaUsageFlags,
    ERegionMask(bfx::AreaHandle* th)
);

PATTERN_FUNCTION(
    "\x41\x56\x48\x83\xEC\x00\x0F\x29\x74\x24\x20\x4C\x8B\xF1",
    "xxxxx?xxxxxxxx",
    ZTimeOfDayManager_SetTime,
    void(ZTimeOfDayManager* th, float32 fNewTime)
);

PATTERN_FUNCTION(
    "\x40\x57\x0F\xB6\x01",
    "xxxxx",
    ZItemConfigDescriptor_GetHashCode,
    uint32(const ZRepositoryID& id, const TArray<ZRepositoryID>& modifierIds)
);

PATTERN_FUNCTION(
    "\x33\xC0\x80\x79\x3C",
    "xxxxx",
    ZHM5CrippleBox_UpdateFlags,
    void(ZHM5CrippleBox* th)
);

PATTERN_FUNCTION(
    "\x40\x53\x41\x56\x41\x57\x48\x83\xEC\x00\x4C\x8B\x79\x08",
    "xxxxxxxxx?xxxx",
    ZHM5CrippleBox_SetDataOnHitman,
    void(TEntityRef<ZHitman5> rHitman, bool bDefaultFlags)
);

PATTERN_FUNCTION(
    "\x48\x89\x5C\x24\x08\x48\x89\x7C\x24\x10\x55\x48\x8B\xEC\x48\x83\xEC\x00\x0F\x10\x89\x28\x02\x00\x00\x0F\x11\x4D\xF0\x44\x0F\xB6\x45\xFE\x44\x0F\xB6\x5D\xF4\x66\x0F\x6F\xC1\x66\x41\x0F\x7E\xC9\x66\x0F\x73\xD8\x00\x66\x0F\x7E\xC2\x66\x0F\x73\xD9\x00\x66\x0F\x7E\xC8\x41\x8D\x0C\x11\x32\xC1\x0F\xB6\x4D\xFA\x88\x45\xF8\x41\x8D\x04\x09\x32\xD0\x88\x55\xF9\x0F\xB6\x55\xFB\x41\x8D\x04\x11\x32\xC8\x88\x4D\xFA\x0F\xB6\x4D\xFC\x41\x8D\x04\x09\x32\xD0\x88\x55\xFB\x0F\xB6\x55\xFD\x41\x8D\x04\x11\x32\xC8\x43\x8D\x04\x01\x32\xD0\x88\x4D\xFC\x0F\xB6\x4D\xFF\x88\x55\xFD\x0F\xB6\x55\xF2\x41\x8D\x04\x09\x41\x32\xC9\x44\x32\xC0\x88\x4D\xFF\x0F\xB6\x4D\xF1\x44\x88\x45\xFE\x48\x8B\x7D\xF8\x0F\xB6\x1F\x8D\x04\x0B\x44\x32\xC8\x8D\x04\x13\x32\xC8\x45\x0F\xB6\xD1\x88\x4D\xF1\x41\x81\xF2\x00\x00\x00\x00\x44\x88\x4D\xF0\x44\x0F\xB6\xC9\x0F\xB6\x4D\xF3\x8D\x04\x0B\x32\xD0\x42\x8D\x04\x1B\x32\xC8\x44\x0F\xB6\xC2\x88\x4D\xF3\x88\x55\xF2\x0F\xB6\xD1\x41\x69\xC2\x00\x00\x00\x00\x41\x33\xC1\x44\x0F\xB6\x4D\xF6\x69\xC8\x00\x00\x00\x00\x41\x33\xC8\x44\x0F\xB6\x45\xF5\x69\xC1\x00\x00\x00\x00\x33\xC2\x69\xC8\x00\x00\x00\x00\x42\x8D\x04\x03\x0F\xB6\xC0\x33\xC8\x42\x8D\x04\x0B\x41\x33\xCB\x0F\xB6\xC0\x69\xD1\x00\x00\x00\x00\x33\xD0\x41\x33\xD0\x69\xCA\x00\x00\x00\x00\x0F\xB6\x55\xF7\x8D\x04\x13\xF3\x0F\x10\x45\xF0",
    "xxxxxxxxxxxxxxxxx?xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx?xxxxxxxx?xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx????xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx????xxxxxxxxxx????xxxxxxxxxx????xxxx????xxxxxxxxxxxxxxxxxxxxx????xxxxxxx????xxxxxxxxxxxx",
    ZHM5Health_GetHP,
    float32(const ZHM5Health* th)
);

PATTERN_FUNCTION(
    "\x48\x89\x5C\x24\x08\x48\x89\x7C\x24\x10\x55\x48\x8B\xEC\x48\x83\xEC\x00\x0F\x10\x89\x38\x02\x00\x00",
    "xxxxxxxxxxxxxxxxx?xxxxxxx",
    ZHM5Health_GetMaxHitpoints,
    float32(const ZHM5Health* th)
);

PATTERN_FUNCTION(
    "\x48\x89\x5C\x24\x08\x48\x89\x74\x24\x10\x48\x89\x7C\x24\x18\x55\x48\x8B\xEC\x48\x83\xEC\x00\x48\x8B\x41\x20",
    "xxxxxxxxxxxxxxxxxxxxxx?xxxx",
    ZCharacterSubcontrollerInventory_GetAmmoInPocketForType,
    uint32_t(ZCharacterSubcontrollerInventory* th, eAmmoType AmmoType)
);

PATTERN_FUNCTION(
    "\x40\x53\x48\x81\xEC\x00\x00\x00\x00\x48\x8B\xD9\x48\x8B\x49\x38",
    "xxxxx????xxxxxxx",
    ZHM5WeaponControl_GetCrosshairScale,
    float(ZHM5WeaponControl* th)
);

PATTERN_FUNCTION(
    "\x48\x89\x5C\x24\x10\x48\x89\x6C\x24\x18\x57\x48\x83\xEC\x00\x48\x8B\xF9\x49\x8B\xE8\x48\x8B\x0A",
    "xxxxxxxxxxxxxx?xxxxxxxxx",
    ZGameKeywordManager_GetKeywords,
    void(ZGameKeywordManager* th, const ZEntityRef& rHolder, const THashSet<int32_t, TDefaultHashSetPolicy<int32_t>>& outKeywords)
);

PATTERN_FUNCTION(
    "\x48\x89\x5C\x24\x08\x57\x48\x83\xEC\x00\x48\x8B\x79\x28\x45\x8B\xD0",
    "xxxxxxxxx?xxxxxxx",
    ZGameKeywordManager_GetKeywordString,
    ZString* (const ZGameKeywordManager* th, ZString& result, int32 nKeywordID)
);

PATTERN_FUNCTION(
    "\x44\x89\x44\x24\x18\x55\x56\x57\x41\x54\x48\x8B\xEC",
    "xxxxxxxxxxxxx",
    ZGameKeywordManager_AddKeyword,
    void(ZGameKeywordManager* th, const ZEntityRef& rHolder, int32_t nKeyword)
);

PATTERN_FUNCTION(
    "\x44\x89\x44\x24\x18\x55\x53\x41\x56",
    "xxxxxxxxx",
    ZGameKeywordManager_RemoveKeyword,
    void(ZGameKeywordManager* th, const ZEntityRef& rHolder, int32_t nKeyword)
);

PATTERN_FUNCTION(
    "\x48\x8B\xC4\x48\x89\x48\x08\x55\x53\x41\x57",
    "xxxxxxxxxxx",
    ZFreeCameraControlEditorStyleEntity_GetSelectedEntities,
    TArray<TEntityRef<ZSpatialEntity>>* (ZFreeCameraControlEditorStyleEntity* th, TArray<TEntityRef<ZSpatialEntity>>& result)
);

PATTERN_FUNCTION(
    "\x40\x55\x53\x57\x48\x8D\xAC\x24\x30\xFF\xFF\xFF",
    "xxxxxxxxxxxx",
    ZFreeCameraControlEditorStyleEntity_MoveCameraToSpatialEntities,
    void(ZFreeCameraControlEditorStyleEntity* th, const TArray<TEntityRef<ZSpatialEntity>>& spatialEntities, bool bAllowZoomToPivot)
);

PATTERN_FUNCTION(
    "\x48\x89\x5C\x24\x08\x48\x89\x6C\x24\x10\x48\x89\x74\x24\x18\x48\x89\x7C\x24\x20\x41\x56\x48\x81\xEC\x00\x00\x00\x00\x48\x8B\xF2\x49\x8B\xD9",
    "xxxxxxxxxxxxxxxxxxxxxxxxx????xxxxxx",
    ZFreeCameraControlEditorStyleEntity_GetSelectionCenter,
    bool(const ZFreeCameraControlEditorStyleEntity* th, const float4& vSelCenter, const float4& vAABBMin, const float4& vAABBMax)
);

PATTERN_FUNCTION(
    "\x48\x89\x5C\x24\x10\x48\x89\x7C\x24\x18\x55\x41\x56\x41\x57\x48\x8D\x6C\x24\xB9\x48\x81\xEC\x00\x00\x00\x00\x48\x8B\xD9",
    "xxxxxxxxxxxxxxxxxxxxxxx????xxx",
    ZCameraUtil_PanCamera,
    void(TEntityRef<ICameraEntity> pCamera, TEntityRef<ZSpatialEntity> pCameraSpatial, const float4& vMouseDelta, const float4& vHookPoint)
);

PATTERN_FUNCTION(
    "\x48\x8B\xC4\x48\x81\xEC\x00\x00\x00\x00\x44\x0F\x29\x40\xC8\x44\x0F\x29\x48\xB8",
    "xxxxxx????xxxxxxxxxx",
    ZFreeCameraControlEditorStyleEntity_OrbitCamera,
    void(ZFreeCameraControlEditorStyleEntity* th, float4 orbitDelta, float4 orbitCenter)
);

PATTERN_FUNCTION(
    "\x48\x8B\xC4\x48\x89\x58\x08\x57\x48\x81\xEC\x00\x00\x00\x00\x48\x8B\x59\x40",
    "xxxxxxxxxxx????xxxx",
    ZFreeCameraControlEditorStyleEntity_Rotate,
    void(ZFreeCameraControlEditorStyleEntity* th, float fDeltaH, float fDeltaV)
);

PATTERN_FUNCTION(
    "\x48\x89\x5C\x24\x10\x48\x89\x6C\x24\x18\x57\x48\x83\xEC\x00\x0F\x29\x74\x24\x50",
    "xxxxxxxxxxxxxx?xxxxx",
    ZFreeCameraControlEditorStyleEntity_ZoomCamera,
    void(ZFreeCameraControlEditorStyleEntity* th, float fZoom)
);

PATTERN_FUNCTION(
    "\x48\x8B\xC4\x48\x89\x58\x10\x57\x48\x81\xEC\x00\x00\x00\x00\x0F\x29\x70\xE8\x48\x8B\xD9",
    "xxxxxxxxxxx????xxxxxxx",
    ZEulerAngleTrajectorySource_GetTrajectoryAtTime,
    SMatrix* (ZEulerAngleTrajectorySource* th, SMatrix* result, ZGameTime& animationTime)
);

PATTERN_FUNCTION(
    "\x48\x89\x5C\x24\x08\x57\x48\x83\xEC\x00\x8B\x41\x58",
    "xxxxxxxxx?xxx",
    ZMorphemeTrajectorySource_GetTrajectoryAtTime,
    SMatrix* (ZMorphemeTrajectorySource* th, SMatrix* result, ZGameTime& animationTime)
);

PATTERN_FUNCTION(
    "\x48\x89\x5C\x24\x10\x48\x89\x74\x24\x18\x57\x48\x83\xEC\x00\x48\x8B\x41\x18\x48\x8B\xD9",
    "xxxxxxxxxxxxxx?xxxxxxx",
    ZBezierSplineTrajectorySource_GetTrajectoryAtTime,
    SMatrix* (ZBezierSplineTrajectorySource* th, SMatrix* result, ZGameTime& animationTime)
);

PATTERN_FUNCTION(
    "\x4C\x8B\x0D\x00\x00\x00\x00\x44\x8B\x81\xC8\x00\x00\x00",
    "xxx????xxxxxxx",
    ZRenderableEntity_IsVisible,
    bool(ZRenderableEntity* th)
);

PATTERN_RELATIVE_FUNCTION(
    "\xE8\x00\x00\x00\x00\x48\x89\x5F\x18\x89\x77\x20\x44\x89\x77\x24\x4D\x85\xFF",
    "x????xxxxxxxxxxxxxx",
    Scaleform_String_String,
    void*(void* th, const char* str)
);

PATTERN_FUNCTION(
    "\x4C\x8B\xDC\x49\x89\x5B\x08\x57\x48\x81\xEC\x90\x00\x00\x00\x66\x0F\x6F\x05\x00\x00\x00\x00\x4D\x8D\x4B\xC8\x49\x8B\x40\x08\x33\xFF",
    "xxxxxxxxxxxxxxxxxxx????xxxxxxxxxx",
    ZScaleformValue_Invoke_ZString,
    void(const ZScaleformValue* th, const char* name, const ZString& arg)
);

PATTERN_FUNCTION(
    "\x40\x53\x48\x83\xEC\x20\x8B\x41\x50\x4D\x8B\xD0\x48\x8B\xDA\x85\xC0\x0F\x88\x00\x00\x00\x00",
    "xxxxxxxxxxxxxxxxxxx????",
    ZMenuResourceIndex_GetPathForResourceID,
    ZString*(ZMenuResourceIndex* th, ZString* out, const ZRuntimeResourceID& rid)
);

PATTERN_FUNCTION(
    "\x48\x89\x5C\x24\x08\x48\x89\x6C\x24\x10\x48\x89\x74\x24\x18\x57\x48\x83\xEC\x50\x48\x8B\xD9\x33",
    "xxxxxxxxxxxxxxxxxxxxxxxx",
    ZLookAtTriggerManager_UnregisterLookAtTrigger,
    void(ZLookAtTriggerManager* th, ZEntityRef* pTrigger)
);

PATTERN_FUNCTION(
    "\x40\x55\x56\x48\x83\xEC\x58\x4C\x8B\x51\x18\x48\x8D\x69\x10\x4C\x8B\x4A\x08\x4D\x8B\xD8\x48\x8B\xF1\x4D\x85\xD2",
    "xxxxxxxxxxxxxxxxxxxxxxxxxxxx",
    ZBoolConditionListenerManager_UnregisterListener,
    void(
        ZBoolConditionListenerManager* th, const TEntityRef<IBoolCondition>& condition,
        const TEntityRef<IBoolConditionListener>& listener
    )
);

PATTERN_FUNCTION(
    "\x48\x89\x5C\x24\x20\x56\x41\x56\x41\x57\x48\x83\xEC\x00\x4C\x8B\x0A",
    "xxxxxxxxxxxxx?xxx",
    ZSplashHintManager_HideController,
    void(ZSplashHintManager* th, TEntityRef<ZSplashHintController>& rController)
);

PATTERN_FUNCTION(
    "\x48\x89\x5C\x24\x08\x57\x48\x83\xEC\x00\x48\x8B\xDA\x48\x8B\xF9\xE8\x00\x00\x00\x00\x48\x85\xC0\x74\x00\x48\x8B\x40\x10",
    "xxxxxxxxx?xxxxxxx????xxxx?xxxx",
    Scaleform_GFx_DisplayObject_GetName,
    Scaleform::GFx::ASString* (const Scaleform::GFx::DisplayObject* th, Scaleform::GFx::ASString& result)
);

PATTERN_FUNCTION(
    "\x48\x83\xEC\x00\x48\x8B\x49\x48\x48\x85\xC9\x74\x00\xE8\x00\x00\x00\x00\x48\x83\xC0\x00\xEB",
    "xxx?xxxxxxxx?x????xxx?x",
    Scaleform_GFx_DisplayObjectBase_GetAlpha,
    Scaleform::Double(const Scaleform::GFx::DisplayObjectBase* const th)
);

PATTERN_FUNCTION(
    "\x40\x53\x48\x83\xEC\x00\xF2\x0F\x11\x8C\x24\x88\x00\x00\x00",
    "xxxxx?xxxxxxxxx",
    Scaleform_GFx_DisplayObjectBase_SetAlpha,
    void(Scaleform::GFx::DisplayObjectBase* const th, Scaleform::Double alpha)
);

PATTERN_FUNCTION(
    "\x48\x89\x5C\x24\x10\x48\x89\x74\x24\x18\x57\x48\x83\xEC\x00\x48\x83\x79\x18\x00\x48\x8B\xF2",
    "xxxxxxxxxxxxxx?xxxx?xxx",
    Scaleform_GFx_FontMap_GetFontMapping,
    bool(Scaleform::GFx::FontMap* const th, Scaleform::GFx::FontMap::MapEntry* pentry, const char* pfontName)
);

PATTERN_FUNCTION(
    "\x40\x53\x48\x83\xEC\x00\x48\x8D\x05\x00\x00\x00\x00\x48\x8B\xD9\x48\x89\x01\xBA\x00\x00\x00\x00\x48\x8D\x0D\x00\x00\x00\x00\xE8\x00\x00\x00\x00\x48\x8B\xC3",
    "xxxxx?xxx????xxxxxxx????xxx????x????xxx",
    Scaleform_String_String2,
    Scaleform::String* (Scaleform::String* const th)
);

PATTERN_FUNCTION(
    "\x48\x89\x5C\x24\x08\x48\x89\x74\x24\x10\x48\x89\x7C\x24\x18\x55\x41\x54\x41\x55\x41\x56\x41\x57\x48\x8D\x6C\x24\xF0\x48\x81\xEC\x00\x00\x00\x00\x4C\x8B\xE2",
    "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx????xxx",
    Scaleform_Render_Text_Paragraph_GetTextFormat,
    Scaleform::Render::Text::TextFormat* (
        const Scaleform::Render::Text::Paragraph* const th,
        Scaleform::Render::Text::TextFormat* result,
        Scaleform::UPInt startPos,
        Scaleform::UPInt endPos)
);

PATTERN_FUNCTION(
    "\x48\x89\x5C\x24\x08\x57\x48\x83\xEC\x00\x4C\x8B\xC2\x48\x8D\x54\x24\x20",
    "xxxxxxxxx?xxxxxxxx",
    Scaleform_Render_Text_Paragraph_GetTextFormatPtr,
    Scaleform::Render::Text::TextFormat* (
        const Scaleform::Render::Text::Paragraph* const th,
        Scaleform::UPInt startPos
        )
);

PATTERN_FUNCTION(
    "\x48\x89\x5C\x24\x08\x48\x89\x74\x24\x10\x57\x48\x83\xEC\x00\x33\xF6\xC7\x41\x08",
    "xxxxxxxxxxxxxx?xxxxx",
    Scaleform_Render_Text_TextFormat_TextFormat,
    void(Scaleform::Render::Text::TextFormat* const th, Scaleform::MemoryHeap* pheap)
);

PATTERN_FUNCTION(
    "\x40\x53\x48\x83\xEC\x00\x48\x89\x6C\x24\x40\x48\x8B\x29",
    "xxxxx?xxxxxxxx",
    Scaleform_Render_Text_TextFormat_Dtor,
    void(Scaleform::Render::Text::TextFormat* const th)
);

PATTERN_FUNCTION(
    "\x41\x54\x41\x55\x48\x83\xEC\x00\x4C\x8B\x59\x20",
    "xxxxxxx?xxxx",
    Scaleform_Render_Text_StyledText_SetTextFormat,
    void(Scaleform::Render::Text::StyledText* const th, const Scaleform::Render::Text::TextFormat* const fmt, Scaleform::UPInt startPos, Scaleform::UPInt endPos)
);

PATTERN_FUNCTION(
    "\x48\x8B\xC4\x4C\x89\x48\x20\x4C\x89\x40\x18\x48\x89\x50\x10\x48\x89\x48\x08\x55\x53\x48\x8D\x68\x88",
    "xxxxxxxxxxxxxxxxxxxxxxxxx",
    Scaleform_Render_Text_Paragraph_SetTextFormat,
    void(Scaleform::Render::Text::Paragraph* const th, Scaleform::Render::Text::Allocator* pallocator, const Scaleform::Render::Text::TextFormat* const fmt, Scaleform::UPInt startPos, Scaleform::UPInt endPos)
);

PATTERN_FUNCTION(
    "\x40\x55\x53\x57\x48\x8B\xEC\x48\x83\xEC\x00\x0F\xB7\x42\x4C",
    "xxxxxxxxxx?xxxx",
    Scaleform_Render_Text_StyledText_SetDefaultTextFormat,
    void(Scaleform::Render::Text::StyledText* const th, const Scaleform::Render::Text::TextFormat* const defaultTextFmt)
);

PATTERN_FUNCTION(
    "\x48\x89\x5C\x24\x08\x57\x48\x83\xEC\x00\x48\x8B\x02\x48\x8B\xFA\x48\x89\x01\x48\x8B\xD9\x48\x83\xC1",
    "xxxxxxxxx?xxxxxxxxxxxxxxx",
    Scaleform_Render_Text_TextFormat_AssignmentOperator,
    Scaleform::Render::Text::TextFormat* (Scaleform::Render::Text::TextFormat* const th, const Scaleform::Render::Text::TextFormat* const srcfmt)
);

PATTERN_FUNCTION(
    "\x40\x53\x48\x83\xEC\x00\x80\xA1\x5B\x01\x00\x00",
    "xxxxx?xxxxxx",
    Scaleform_Render_Text_DocView_SetTextFormat,
    void(Scaleform::Render::Text::DocView* const th, const Scaleform::Render::Text::TextFormat* const fmt, Scaleform::UPInt startPos, Scaleform::UPInt endPos)
);

PATTERN_FUNCTION(
    "\x40\x53\x48\x83\xEC\x00\x48\x8B\x41\x48\x48\x8B\xD9\x48\x85\xC0\x75",
    "xxxxx?xxxxxxxxxxx",
    Scaleform_GFx_DisplayObjectBase_GetRenderNode,
    Scaleform::Render::TreeNode* (const Scaleform::GFx::DisplayObjectBase* const th)
);

PATTERN_FUNCTION(
    "\x40\x53\x48\x83\xEC\x00\xBA\x00\x00\x00\x00\x48\x8B\xD9\xE8\x00\x00\x00\x00\x80\x88\xA0\x00\x00\x00",
    "xxxxx?x????xxxx????xxxxxx",
    Scaleform_Render_TreeText_NotifyLayoutChanged,
    void(Scaleform::Render::TreeText* const th)
);

PATTERN_FUNCTION(
    "\x48\x89\x5C\x24\x08\x48\x89\x6C\x24\x10\x48\x89\x74\x24\x18\x57\x48\x83\xEC\x00\x41\x0F\xB6\xD8",
    "xxxxxxxxxxxxxxxxxxx?xxxx",
    Scaleform_GFx_TextField_GetText,
    Scaleform::GFx::ASString* (const Scaleform::GFx::TextField* const th, Scaleform::GFx::ASString& result, bool reqHtml)
);

PATTERN_FUNCTION(
    "\x48\x8B\x41\x20\x48\x8B\x48\x10\x48\x8B\x49\x18",
    "xxxxxxxxxxxx",
    Scaleform_GFx_InteractiveObject_GetStringManager,
    Scaleform::GFx::ASStringManager* (const Scaleform::GFx::InteractiveObject* const th)
);

PATTERN_FUNCTION(
    "\x48\x85\xD2\x75\x00\x48\x8D\x41\x48",
    "xxxx?xxxx",
    Scaleform_GFx_ASStringManager_CreateStringNode,
    Scaleform::GFx::ASStringNode* (Scaleform::GFx::ASStringManager* const th, const char* pstr)
);

PATTERN_FUNCTION(
    "\x40\x53\x48\x83\xEC\x00\x48\x8B\xD9\x48\x8B\x49\x10\x48\x3B\xCB",
    "xxxxx?xxxxxxxxxx",
    Scaleform_GFx_ASStringNode_ReleaseNode,
    void(Scaleform::GFx::ASStringNode* const th)
);

PATTERN_FUNCTION(
    "\x40\x53\x56\x41\x54\x41\x57\x48\x83\xEC\x00\x45\x33\xE4\x48\x8D\x05",
    "xxxxxxxxxx?xxxxxx",
    Scaleform_Render_FilterSet_FilterSet,
    Scaleform::Render::FilterSet* (Scaleform::Render::FilterSet* const th, Scaleform::Render::Filter* filter)
);

PATTERN_FUNCTION(
    "\x48\x89\x5C\x24\x08\x48\x89\x74\x24\x10\x57\x48\x83\xEC\x00\x48\x83\x79\x18",
    "xxxxxxxxxxxxxx?xxxx",
    Scaleform_Render_FilterSet_AddFilter,
    void(Scaleform::Render::FilterSet* const th, Scaleform::Render::Filter* filter)
);

PATTERN_FUNCTION(
    "\x48\x89\x5C\x24\x08\x57\x48\x83\xEC\x00\x89\x51\x10",
    "xxxxxxxxx?xxx",
    Scaleform_Render_BlurFilterImpl_BlurFilterImpl,
    void(Scaleform::Render::BlurFilterImpl* th, Scaleform::Render::FilterType type, const Scaleform::Render::BlurFilterParams* params)
);

PATTERN_FUNCTION(
    "\x48\x89\x5C\x24\x18\x89\x54\x24\x10\x56\x48\x83\xEC\x00\x48\x8D\x54\x24\x48",
    "xxxxxxxxxxxxx?xxxxx",
    ZTextListData_TryGetText,
    bool(const ZTextListData* const th, int32 nNameHash, ZString& sText, int32_t& outMarkupResult)
);

PATTERN_FUNCTION(
    "\x4C\x8B\xC1\x48\xB8\x00\x00\x00\x00\x00\x00\x00\x00\x49\x81\xE0\x00\x00\x00\x00\x49\x2B\xC8\x48\x83\xE9\x00\x48\xF7\xE9\x49\x8B\x40\x20",
    "xxxxx????????xxx????xxxxxx?xxxxxxx",
    Scaleform_Render_ContextImpl_Entry_GetReadOnlyDataBase,
    const Scaleform::Render::ContextImpl::EntryData* (const Scaleform::Render::ContextImpl::Entry* const th)
);

PATTERN_FUNCTION(
    "\x48\x89\x5C\x24\x10\x48\x89\x74\x24\x18\x57\x48\x83\xEC\x00\x48\x8B\x99\xE0\x00\x00\x00",
    "xxxxxxxxxxxxxx?xxxxxxx",
    Scaleform_GFx_TextField_SetSelectable,
    void(Scaleform::GFx::TextField* const th, bool v)
);

PATTERN_FUNCTION(
    "\x40\x53\x48\x83\xEC\x00\x48\x8B\xD9\x48\x8B\x49\x10\xE8\x00\x00\x00\x00\x48\x8B\x03",
    "xxxxx?xxxxxxxx????xxx",
    Scaleform_Render_Text_DocView_SetParagraphFormat,
    void(Scaleform::Render::Text::DocView* const th, const Scaleform::Render::Text::ParagraphFormat* const fmt, Scaleform::UPInt startPos, Scaleform::UPInt endPos)
);

PATTERN_FUNCTION(
    "\x48\x89\x5C\x24\x08\x48\x89\x74\x24\x10\x57\x48\x83\xEC\x00\x48\x8B\xF2\x48\x8B\xF9\x66\x66\x66\x0F\x1F\x84\x00\x00\x00\x00\x00",
    "xxxxxxxxxxxxxx?xxxxxxxxxxxxxxxxx",
    ZMorphemeNetworkDef_GetAnimSource,
    MR::IAnimSource* (MR::NetworkDef* pNetworkDef, IVariationInstance* pVariationInstance, uint32 nNodeID)
);
