#pragma once

#include "IComponentInterface.h"
#include "ZScaleform.h"
#include "THashMap.h"
#include "ZResource.h"
#include "IUIDataListener.h"
#include "ZUIDataProvider.h"

class IUIControlsManager {
public:
    virtual void Update(float fDeltaTime) = 0;
};

struct SUIResource {
    ZRuntimeResourceID rid;
    size_t iHashCode;
    ZString sPath;
    int32_t nUseCount;
    bool bLoadedInMovie;
};

class IUIControlEntity {
public:
    virtual ~IUIControlEntity() = 0;
};

class IControlLayoutChangedHandler {
public:
    virtual void HandleControlLayoutChanged() = 0;
};

class ZUILayoutEntity : public ZEntityImpl {};

class ZUIControlTreeEntity;

class ZUIControlEntity :
    public ZEntityImpl,
    public IUIDataListener,
    public ZUIDataProvider,
    public IUIControlEntity,
    public IControlLayoutChangedHandler {
public:
    enum class EAlignment : int32_t {
        TopLeft = 0,
        TopCenter = 1,
        TopRight = 2,
        CenterLeft = 3,
        Center = 4,
        CenterRight = 5,
        BottomLeft = 6,
        BottomCenter = 7,
        BottomRight = 8,
        StretchCenter = 9,
        StretchHorizontalTop = 10,
        StretchHorizontalCenter = 11,
        StretchHorizontalBottom = 12,
        StretchVerticalLeft = 13,
        StretchVerticalCenter = 14,
        StretchVerticalRight = 15
    };

    enum class EScaleMode : int32_t {
        Manual = 0,
        ResolutionScale = 1,
        ResolutionScaleAspect = 2,
        ResolutionScaleAspectFill = 3
    };

    struct SImpl {
        ZScaleformValue m_DisplayObject;
        ZScaleformValue m_Container;
        ZScaleformValue m_AttachContainer;
    };

    PAD(0x60); // 0x70
    ZString m_sClassName; // 0xD0
    TResourcePtr<SGFxMovieResource> m_pMovieResource; // 0xE0
    TArray<TEntityRef<ZUIControlEntity>> m_aChildren; // 0xE8
    TEntityRef<ZUIControlEntity> m_pParentContainerOverride; // 0x100
    TEntityRef<ZUIDataProvider> m_pDataProvider; // 0x110
    bool m_bForwardDataToChildren; // 0x120
    ZString m_sDataPath; // 0x128
    EAlignment m_eAlignment; // 0x138
    SVector3 m_vPositionOffset; // 0x13C
    SVector3 m_vRotation; // 0x148
    float32 m_fAlpha; // 0x154
    SVector2 m_vLayoutSize; // 0x158
    bool m_bUseContentSize; // 0x160
    SVector2 m_vAlignment; // 0x164
    EScaleMode m_eScaleMode; // 0x16C
    SVector2 m_vScaleManual; // 0x170
    SVector2 m_vScaleResolutionBase; // 0x178
    bool m_bIsContainer; // 0x180
    TEntityRef<ZUILayoutEntity> m_pLayoutEntity; // 0x188
    bool m_bIsVisibleInExternalBuild; // 0x198
    bool m_bIsVisible; // 0x199
    bool m_bMouseEnabled; // 0x19A
    bool m_bAutoAttachChildren; // 0x19B
    PAD(0x34); // 0x19C
    TEntityRef<ZUIControlTreeEntity> m_pTree; // 0x1D0
    TArray<TEntityRef<ZUIControlEntity>>* m_aRuntimeChildren; // 0x1E0
    PAD(0x30); // 0x1E8
    SImpl* m_pImpl; // 0x218
};

class ZUIControlsMainMovieEntity;

class ZUIControlTreeEntity : public ZEntityImpl {
public:
    TEntityRef<ZUIControlEntity> m_pRootControlEntity;
    TEntityRef<ZUIControlsMainMovieEntity> m_pAttachMovie;
    ZScaleformValue m_TreeDisplayObject;
    THashMap<TEntityRef<ZUIControlEntity>, TResourcePtr<SGFxMovieResource>, TDefaultHashMapPolicy<TEntityRef<ZUIControlEntity>>> m_aMovieResources;
};

class ZUIControlsManager : public IComponentInterface, public IUIControlsManager {
public:
    PAD(0xA0); // 0x10
    THashMap<ZScaleformMovie, TArray<SUIResource>, TDefaultHashMapPolicy<ZScaleformMovie>> m_aRegisteredResources; // 0xB0
    TArray<TEntityRef<ZUIControlTreeEntity>> m_aControlTrees; // 0xD0
};
