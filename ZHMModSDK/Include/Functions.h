#pragma once

#include "Common.h"
#include "EngineFunction.h"
#include "Glacier/ZConfigCommand.h"
#include "Glacier/ZInput.h"
#include "Glacier/ZMath.h"
#include "Glacier/ZPrimitives.h"
#include "Glacier/ZResource.h"
#include "Glacier/Reflection.h"
#include "Glacier/ZDelegate.h"
#include "Glacier/ZInventory.h"
#include "Glacier/EDynamicEntityType.h"
#include "Glacier/ZScaleform.h"
#include "Glacier/ZMorpheme.h"

class ZHitman5;
class ZActor;
class ZDynamicObject;
class ZString;
class ZScaleformValue;
class ZMenuResourceIndex;
class ZSplashHintManager;
class ZSplashHintController;
class ZLookAtTriggerManager;
class ZBoolConditionListenerManager;
class IBoolCondition;
class IBoolConditionListener;
class ZHM5BaseCharacter;
class ZCameraEntity;
class ZSpatialEntity;
class ZEngineAppCommon;
class IRenderDestinationEntity;
class ZInputAction;
class ZHM5InputControl;
class ZEntityRef;
class ZEntityManager;
class IEntityFactory;
struct SMatrix;
class ZGlobalOutfitKit;
class ZItemSpawner;
class ZResourceContainer;
class ZResourceIndex;
class ZHM5Animator;
class ZHM5CrippleBox;
class ZRagdollHandler;
class ZInputActionManager;
class IItem;
class ZSetpieceEntity;
struct SExternalReferences;
class ZTemplateEntityFactory;
struct STemplateEntityFactory;
class ZTemplateInstaller;
class ZTemplateBlueprintInstaller;
class ZResourcePending;
class ZEntityType;
class ZEntityImpl;
class ZUIText;
class ZActorInventoryHandler;
class ZWorldInventory;
class IItemBase;
class ZSituationManager;
class ISituation;
class ZStashPointEntity;
class ZTimeOfDayManager;
class ZHM5Health;
class ZHM5WeaponControl;
class ZGameKeywordManager;
class ZFreeCameraControlEditorStyleEntity;
class ICameraEntity;
class ZEulerAngleTrajectorySource;
class ZMorphemeTrajectorySource;
class ZBezierSplineTrajectorySource;
class ZGameTime;
class ZRenderableEntity;
class ZTextListData;

namespace bfx {
    class AreaHandle;
}

class ZHMSDK_API Functions {
public:
    static EngineFunction<void(ZActor* th)>* ZActor_OnOutfitChanged;
    static EngineFunction<void(ZActor* th)>* ZActor_ReviveActor;
    static EngineFunction<void(ZDynamicObject* th, ZString& result)>* ZDynamicObject_ToString;
    static EngineFunction<ZDynamicObject*(
        ZDynamicObject& result, const char* pData, uint32_t nLength, bool bUnused, ZString sName
    )>* ZJsonDeserializer_Deserialize;
    static EngineFunction<void(ZHM5BaseCharacter* th, bool inMotion)>* ZHM5BaseCharacter_ActivateRagdoll;
    static EngineFunction<void(ZHM5BaseCharacter* th)>* ZHM5BaseCharacter_DeactivateRagdoll;
    static EngineFunction<ZCameraEntity*()>* GetCurrentCamera;
    //static EngineFunction<void(ZSpatialEntity* th, SMatrix* out)>* ZSpatialEntity_WorldTransform;
    static EngineFunction<void(ZEngineAppCommon* th)>* ZEngineAppCommon_CreateFreeCameraAndControl;

    static EngineFunction<TEntityRef<IRenderDestinationEntity>*(
        ZCameraManager* th, TEntityRef<IRenderDestinationEntity>* result
    )>* ZCameraManager_GetActiveRenderDestinationEntity;

    static EngineFunction<float(ZInputAction* th, int32_t controllerId)>* ZInputAction_Analog;
    static EngineFunction<bool(ZInputAction* th, int32_t controllerId)>* ZInputAction_Digital;
    //static EngineFunction<TEntityRef<ZHitman5>*(ZPlayerRegistry* th, TEntityRef<ZHitman5>* out)>* ZPlayerRegistry_GetLocalPlayer;
    static EngineFunction<ZHM5InputControl*(ZHM5InputManager* th)>* ZHM5InputManager_GetInputControlForLocalPlayer;
    static EngineFunction<void(ZResourceManager* th, ZResourceIndex index)>* ZResourceManager_UninstallResource;

    static EngineFunction<ZEntityRef*(
        ZEntityManager* th, ZEntityRef& result, const ZString& sDebugName, IEntityFactory* pEntityFactory,
        const ZEntityRef& transformParent, const SExternalReferences& externalRefs, uint64_t entityId
    )>* ZEntityManager_NewEntity;

    static EngineFunction<void(const ZSpatialEntity* th)>* ZSpatialEntity_UpdateCachedWorldMat;

    static EngineFunction<void(
        ZEntityManager* th, const ZEntityRef& entityRef, const SExternalReferences& externalRefs
    )>* ZEntityManager_DeleteEntity;

    static EngineFunction<void(
        ZHitman5* th, TEntityRef<ZGlobalOutfitKit> rOutfitKit, int32_t nCharset, int32_t nVariation,
        bool bEnableOutfitModifiers, bool bIgnoreOutifChange
    )>* ZHitman5_SetOutfit;

    static EngineFunction<void(
        ZActor* th, TEntityRef<ZGlobalOutfitKit> rOutfit, int32_t charset, int32_t variation, bool bNude
    )>* ZActor_SetOutfit;

    static EngineFunction<void(ZItemSpawner* th)>* ZItemSpawner_RequestContentLoad;

    static EngineFunction<ZCharacterSubcontrollerInventory::SCreateItem*(
        ZCharacterSubcontrollerInventory* th,
        const ZRepositoryID& repId,
        const ZString& sOnlineInstanceId,
        const TArray<ZRepositoryID>& instanceModifiersToApply,
        ZCharacterSubcontrollerInventory::ECreateItemType createItemType
    )>* ZCharacterSubcontrollerInventory_CreateItem;

    static EngineFunction<void(
        ZResourceContainer* th, ZResourceIndex index, TArray<ZResourceIndex>& indices, TArray<unsigned char>& flags
    )>* ZResourceContainer_GetResourceReferences;

    static EngineFunction<void(ZHM5BaseCharacter* th, const ZString& request)>*
    ZHM5BaseCharacter_SendRequestToChildNetworks;

    static EngineFunction<void(ZHM5Animator* th, float* time)>* ZHM5Animator_ActivateRagdollToAnimationBlend;

    static EngineFunction<void(ZHM5BaseCharacter* th, float time, bool inMotion, bool upperBody, float a5, bool a6)>*
    ZHM5BaseCharacter_ActivatePoweredRagdoll;

    static EngineFunction<void(
        ZRagdollHandler* th, const float4& position, const float4& impulse, uint32_t boneIndex, bool randomize
    )>* ZRagdollHandler_ApplyImpulseOnRagdoll;

    static EngineFunction<ZInputTokenStream::ZTokenData*(ZInputTokenStream* th, ZInputTokenStream::ZTokenData* result)>*
    ZInputTokenStream_ParseToken;

    static EngineFunction<bool(ZInputActionManager* th, ZInputTokenStream* pkStream)>*
    ZInputActionManager_ParseAsignment;

    static EngineFunction<void(
        ZActor* th, TEntityRef<IItem> rKillItem, TEntityRef<ZSetpieceEntity> rKillSetpiece, EDamageEvent eDamageEvent,
        EDeathBehavior eDeathBehavior
    )>* ZActor_KillActor;

    static EngineFunction<void(const char* pCommandName, const char* argv)>* ZConfigCommand_ExecuteCommand;
    static EngineFunction<ZConfigCommand*(uint32_t commandNameHash)>* ZConfigCommand_GetConfigCommand;
    static EngineFunction<ZConfigCommand*()>* ZConfigCommand_First;

    static EngineFunction<ZDynamicObject*(
        ZDynamicObject* th, const ZString& p_Key, const ZDynamicObject& p_Value
    )>* ZDynamicObject_Set;

    static EngineFunction<void(ZTemplateEntityFactory* th, STemplateEntityFactory* data, ZResourcePending& pending)>*
    ZTemplateEntityFactory_ZTemplateEntityFactory;

    static EngineFunction<void(ZResourceContainer* th, ZResourceIndex& out, const ZRuntimeResourceID rid)>*
    ZResourceContainer_AddResourceInternal;

    static EngineFunction<void(
        ZResourceReader* th, const ZResourceIndex& index, ZResourceDataPtr pData, uint32_t dataSize
    )>* ZResourceReader_ZResourceReader;

	static EngineFunction<void(ZResourceReader* th)>* ZResourceReader_Dtor;

    static EngineFunction<bool(ZTemplateInstaller* th, ZResourcePending* ResourcePending)>*
    ZTemplateInstaller_Install;

    static EngineFunction<bool(ZTemplateBlueprintInstaller* th, ZResourcePending* ResourcePending)>*
    ZTemplateBlueprintInstaller_Install;

    static EngineFunction<ZEntityType*(ZEntityImpl* th, uint32_t nUniqueMapMask)>* ZEntityImpl_EnsureUniqueType;

    static EngineFunction<void(ZResourceContainer* th, ZRuntimeResourceID rid, SResourceReferenceFlags flags)>*
    ZResourceContainer_AddResourceReferenceInternal;

    static EngineFunction<void(ZResourceContainer* th, ZResourceIndex index)>*
    ZResourceContainer_AcquireResourceReferences;

    static EngineFunction<void(ZString::ZImpl* th)>* ZString_ZImpl_Free;

    static EngineFunction<ZString::ZImpl*(const char* buf, size_t size)>* ZStringCollection_Allocate;

    static EngineFunction<bool(
        ZActorInventoryHandler* th, const ZRepositoryID& id
    )>* ZActorInventoryHandler_RequestItem;
    static EngineFunction<bool(ZActorInventoryHandler* th, const TEntityRef<IItem>& rItem
    )>* ZActorInventoryHandler_ItemAddToInventory;
    static EngineFunction<bool(
        ZActorInventoryHandler* th,
        const TEntityRef<IItem>& rItem,
        EAttachLocation eLocation,
        EGameTension eMaxTension,
        bool bLeftHand,
        bool bMainWeapon,
        bool bGiveItem
    )>* ZActorInventoryHandler_ItemPickup;
    static EngineFunction<void(ZActorInventoryHandler* th)>* ZActorInventoryHandler_UpdateAfterAttachChange;
    static EngineFunction<void(ZActorInventoryHandler* th)>* ZActorInventoryHandler_FinalizePendingItems;

    static EngineFunction<uint64_t(
        ZEntityManager* th, ZEntityRef& entityRef, EDynamicEntityType dynamicEntityType, uint8 flags
    )>* ZEntityManager_GenerateDynamicObjectID;
    static EngineFunction<uint64_t(
        ZEntityManager* th, uint64_t baseID, EDynamicEntityType dynamicEntityType
    )>* ZEntityManager_GenerateDynamicObjectID2;

    static EngineFunction<uint32(
        ZWorldInventory* th,
        const ZRepositoryID& repId,
        ZDelegate<void(uint32_t, TEntityRef<IItemBase>)> callback,
        uint64_t entityID,
        bool bLoading,
        const ZEntityRef& rParentSpatial,
        const ZEntityRef& rCreator
    )>* ZWorldInventory_RequestNewItem;

    static EngineFunction<void(
        ZWorldInventory* th,
        TEntityRef<IItemBase> rItemInc
    )>* ZWorldInventory_DestroyItem;

    // The situation must still be alive.
    static EngineFunction<void(
        ZSituationManager* th,
        const TEntityRef<ISituation>& rSituation
    )>* ZSituationManager_RemoveSituation;

    static EngineFunction<ZResourceIndex*(
        ZResourceManager* th,
        ZResourceIndex& result,
        const ZRuntimeResourceID& ridResource,
        int32_t nPriority,
        bool& bOutStartLoading
    )>* ZResourceManager_GetResourceIndex;

    static EngineFunction<bool(ZResourceContainer* th, uint8 packageId)>* ZResourceContainer_UnmountPackages;

    static EngineFunction<uint16(ZRoomManager* th, const float4& vPointWS)>* ZRoomManager_GetRoomFromPoint;

    static EngineFunction<void(ZStashPointEntity* th)>* ZStashPointEntity_RequestContentLoad;
    static EngineFunction<void(ZStashPointEntity* th, const ZRepositoryID& id)>* ZStashPointEntity_SpawnOutfit;
    static EngineFunction<uint32_t(
        ZStashPointEntity* th,
        const ZRepositoryID& repId,
        const TArray<ZRepositoryID>& instanceModifiersToApply,
        bool isContainerItem
    )>* ZStashPointEntity_SpawnItem;

    static EngineFunction<bool(const ZString& optionName, bool defaultValue)>* GetApplicationOptionBool;

    static EngineFunction<ERegionMask(bfx::AreaHandle* th)>* AreaHandle_GetAreaUsageFlags;

    static EngineFunction<void(ZTimeOfDayManager* th, float32 fNewTime)>* ZTimeOfDayManager_SetTime;

    static EngineFunction<uint32(
        const ZRepositoryID& id, const TArray<ZRepositoryID>& modifierIds
    )>* ZItemConfigDescriptor_GetHashCode;

    static EngineFunction<void(ZHM5CrippleBox* th)>* ZHM5CrippleBox_UpdateFlags;
    static EngineFunction<void(TEntityRef<ZHitman5> rHitman, bool bDefaultFlags)>* ZHM5CrippleBox_SetDataOnHitman;

    static EngineFunction<float32(const ZHM5Health* th)>* ZHM5Health_GetHP;
    static EngineFunction<float32(const ZHM5Health* th)>* ZHM5Health_GetMaxHitpoints;

    static EngineFunction<uint32_t(
        ZCharacterSubcontrollerInventory* th, eAmmoType AmmoType
    )>* ZCharacterSubcontrollerInventory_GetAmmoInPocketForType;

    static EngineFunction<float(ZHM5WeaponControl* th)>* ZHM5WeaponControl_GetCrosshairScale;

    static EngineFunction<void(
        ZGameKeywordManager* th,
        const ZEntityRef& rHolder,
        const THashSet<int32_t, TDefaultHashSetPolicy<int32_t>>& outKeywords
    )>* ZGameKeywordManager_GetKeywords;
    static EngineFunction<ZString*(
        const ZGameKeywordManager* th,
        ZString& result,
        int32 nKeywordID
    )>* ZGameKeywordManager_GetKeywordString;
    static EngineFunction<void(
        ZGameKeywordManager* th,
        const ZEntityRef& rHolder,
        int32_t nKeyword
    )>* ZGameKeywordManager_AddKeyword;
    static EngineFunction<void(
        ZGameKeywordManager* th,
        const ZEntityRef& rHolder,
        int32_t nKeyword
    )>* ZGameKeywordManager_RemoveKeyword;

    static EngineFunction<TArray<TEntityRef<ZSpatialEntity>>* (
        ZFreeCameraControlEditorStyleEntity* th, TArray<TEntityRef<ZSpatialEntity>>& result
        )>* ZFreeCameraControlEditorStyleEntity_GetSelectedEntities;

    static EngineFunction<void(
        ZFreeCameraControlEditorStyleEntity* th,
        const TArray<TEntityRef<ZSpatialEntity>>& spatialEntities,
        bool bAllowZoomToPivot
        )>* ZFreeCameraControlEditorStyleEntity_MoveCameraToSpatialEntities;

    static EngineFunction<bool(
        const ZFreeCameraControlEditorStyleEntity* th,
        const float4& vSelCenter,
        const float4& vAABBMin,
        const float4& vAABBMax
        )>* ZFreeCameraControlEditorStyleEntity_GetSelectionCenter;

    static EngineFunction<void(
        TEntityRef<ICameraEntity> pCamera,
        TEntityRef<ZSpatialEntity> pCameraSpatial,
        const float4& vMouseDelta,
        const float4& vHookPoint
        )>* ZCameraUtil_PanCamera;

    static EngineFunction<void(
        ZFreeCameraControlEditorStyleEntity* th,
        float4 orbitDelta,
        float4 orbitCenter
        )>* ZFreeCameraControlEditorStyleEntity_OrbitCamera;

    static EngineFunction<void(
        ZFreeCameraControlEditorStyleEntity* th,
        float fDeltaH,
        float fDeltaV)>* ZFreeCameraControlEditorStyleEntity_Rotate;

    static EngineFunction<void(
        ZFreeCameraControlEditorStyleEntity* th,
        float fZoom)>* ZFreeCameraControlEditorStyleEntity_ZoomCamera;

    static EngineFunction<SMatrix* (
        ZEulerAngleTrajectorySource* th, SMatrix* result, ZGameTime& animationTime
    )>* ZEulerAngleTrajectorySource_GetTrajectoryAtTime;

    static EngineFunction<SMatrix* (
        ZMorphemeTrajectorySource* th, SMatrix* result, ZGameTime& animationTime
    )>* ZMorphemeTrajectorySource_GetTrajectoryAtTime;

    static EngineFunction<SMatrix* (
        ZBezierSplineTrajectorySource* th, SMatrix* result, ZGameTime& animationTime
    )>* ZBezierSplineTrajectorySource_GetTrajectoryAtTime;

    static EngineFunction<bool(ZRenderableEntity* th)>* ZRenderableEntity_IsVisible;

    static EngineFunction<void*(void* th, const char* str)>* Scaleform_String_String;

    static EngineFunction<void(const ZScaleformValue* th, const char* name, const ZString& arg)>*
    ZScaleformValue_Invoke_ZString;

    static EngineFunction<ZString*(ZMenuResourceIndex* th, ZString* out, const ZRuntimeResourceID& rid)>*
    ZMenuResourceIndex_GetPathForResourceID;

    static EngineFunction<void(ZLookAtTriggerManager* th, ZEntityRef* pTrigger)>*
    ZLookAtTriggerManager_UnregisterLookAtTrigger;

    static EngineFunction<void(
        ZBoolConditionListenerManager* th, const TEntityRef<IBoolCondition>& condition,
        const TEntityRef<IBoolConditionListener>& listener
    )>* ZBoolConditionListenerManager_UnregisterListener;

    // Also removes queued controllers and clears the reference.
    static EngineFunction<void(ZSplashHintManager* th, TEntityRef<ZSplashHintController>& rController)>*
    ZSplashHintManager_HideController;

    static EngineFunction<Scaleform::GFx::ASString* (
        const Scaleform::GFx::DisplayObject* th, Scaleform::GFx::ASString& result
        )>* Scaleform_GFx_DisplayObject_GetName;

    static EngineFunction<Scaleform::Double(
        const Scaleform::GFx::DisplayObjectBase* const th
    )>* Scaleform_GFx_DisplayObjectBase_GetAlpha;

    static EngineFunction<void(
        Scaleform::GFx::DisplayObjectBase* const th,
        Scaleform::Double alpha
        )>* Scaleform_GFx_DisplayObjectBase_SetAlpha;

    static EngineFunction<bool(
        Scaleform::GFx::FontMap* const th,
        Scaleform::GFx::FontMap::MapEntry* pentry,
        const char* pfontName
        )>* Scaleform_GFx_FontMap_GetFontMapping;

    static EngineFunction<Scaleform::String* (Scaleform::String* const th)>* Scaleform_String_String2;

    static EngineFunction<Scaleform::Render::Text::TextFormat* (
        const Scaleform::Render::Text::Paragraph* const th,
        Scaleform::Render::Text::TextFormat* result,
        Scaleform::UPInt startPos,
        Scaleform::UPInt endPos
        )>* Scaleform_Render_Text_Paragraph_GetTextFormat;

    static EngineFunction<Scaleform::Render::Text::TextFormat* (
        const Scaleform::Render::Text::Paragraph* const th,
        Scaleform::UPInt startPos
        )>* Scaleform_Render_Text_Paragraph_GetTextFormatPtr;

    static EngineFunction<void(
        Scaleform::Render::Text::TextFormat* const th,
        Scaleform::MemoryHeap* pheap
        )>* Scaleform_Render_Text_TextFormat_TextFormat;

    static EngineFunction<void(Scaleform::Render::Text::TextFormat* const th)>* Scaleform_Render_Text_TextFormat_Dtor;

    static EngineFunction<void(
        Scaleform::Render::Text::StyledText* const th,
        const Scaleform::Render::Text::TextFormat* const fmt,
        Scaleform::UPInt startPos,
        Scaleform::UPInt endPos
        )>* Scaleform_Render_Text_StyledText_SetTextFormat;

    static EngineFunction<void(
        Scaleform::Render::Text::Paragraph* const th,
        Scaleform::Render::Text::Allocator* pallocator,
        const Scaleform::Render::Text::TextFormat* const fmt,
        Scaleform::UPInt startPos,
        Scaleform::UPInt endPos
        )>* Scaleform_Render_Text_Paragraph_SetTextFormat;

    static EngineFunction<void(
        Scaleform::Render::Text::StyledText* const th,
        const Scaleform::Render::Text::TextFormat* const defaultTextFmt
        )>* Scaleform_Render_Text_StyledText_SetDefaultTextFormat;

    static EngineFunction<Scaleform::Render::Text::TextFormat* (
        Scaleform::Render::Text::TextFormat* const th,
        const Scaleform::Render::Text::TextFormat* const srcfmt
        )>* Scaleform_Render_Text_TextFormat_AssignmentOperator;

    static EngineFunction<void(
        Scaleform::Render::Text::DocView* const th,
        const Scaleform::Render::Text::TextFormat* const fmt,
        Scaleform::UPInt startPos,
        Scaleform::UPInt endPos
        )>* Scaleform_Render_Text_DocView_SetTextFormat;

    static EngineFunction<Scaleform::Render::TreeNode* (
        const Scaleform::GFx::DisplayObjectBase* const th
        )>* Scaleform_GFx_DisplayObjectBase_GetRenderNode;

    static EngineFunction<void(Scaleform::Render::TreeText* const th)>* Scaleform_Render_TreeText_NotifyLayoutChanged;

    static EngineFunction<Scaleform::GFx::ASString* (
        const Scaleform::GFx::TextField* const th,
        Scaleform::GFx::ASString& result,
        bool reqHtml
        )>* Scaleform_GFx_TextField_GetText;

    static EngineFunction<Scaleform::GFx::ASStringManager* (
        const Scaleform::GFx::InteractiveObject* const th
        )>* Scaleform_GFx_InteractiveObject_GetStringManager;

    static EngineFunction<Scaleform::GFx::ASStringNode* (
        Scaleform::GFx::ASStringManager* const th,
        const char* pstr
        )>* Scaleform_GFx_ASStringManager_CreateStringNode;

    static EngineFunction<void(
        Scaleform::GFx::ASStringNode* const th
        )>* Scaleform_GFx_ASStringNode_ReleaseNode;

    static EngineFunction<Scaleform::Render::FilterSet* (
        Scaleform::Render::FilterSet* const th,
        Scaleform::Render::Filter* filter
        )>* Scaleform_Render_FilterSet_FilterSet;

    static EngineFunction<void(
        Scaleform::Render::FilterSet* const th,
        Scaleform::Render::Filter* filter
        )>* Scaleform_Render_FilterSet_AddFilter;

    static EngineFunction<void(
        Scaleform::Render::BlurFilterImpl* th,
        Scaleform::Render::FilterType type,
        const Scaleform::Render::BlurFilterParams* params
        )>* Scaleform_Render_BlurFilterImpl_BlurFilterImpl;

    static EngineFunction<bool(
        const ZTextListData* const th, int32 nNameHash, ZString& sText, int32_t& outMarkupResult
        )>* ZTextListData_TryGetText;

    static EngineFunction<const Scaleform::Render::ContextImpl::EntryData* (
        const Scaleform::Render::ContextImpl::Entry* const th
        )>* Scaleform_Render_ContextImpl_Entry_GetReadOnlyDataBase;

    static EngineFunction<void(Scaleform::GFx::TextField* const th, bool v)>* Scaleform_GFx_TextField_SetSelectable;

    static EngineFunction<void(
        Scaleform::Render::Text::DocView* const th,
        const Scaleform::Render::Text::ParagraphFormat* const fmt,
        Scaleform::UPInt startPos,
        Scaleform::UPInt endPos
        )>* Scaleform_Render_Text_DocView_SetParagraphFormat;

    static EngineFunction<MR::IAnimSource* (
        MR::NetworkDef* pNetworkDef, IVariationInstance* pVariationInstance, uint32 nNodeID
        )>* ZMorphemeNetworkDef_GetAnimSource;
};
