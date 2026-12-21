#pragma once

#include "ZPageController.h"

class ZUIControlEntity;
class ZMenuControllerEntity;

class ZGameUIMenuEntity : public ZEntityImpl {
public:
    PAD(0x8); // 0x18
    TEntityRef<ZUIControlEntity> m_pMenuRoot; // 0x20
    TEntityRef<ZUINavigationNodeBase> m_pNavigationRoot; // 0x30
    TEntityRef<ZMenuControllerEntity> m_pMenuControllerEntity; // 0x40
};

class ZGameUIManagerEntity : public ZEntityImpl {
public:
    TArray<TEntityRef<ZGameUIMenuEntity>> m_pMenus; // 0x18
};

class IUITextureRequestResolver {
public:
    virtual void IUITextureRequestResolver_Unk0() = 0;
};

class ZGameUIManager :
    public IComponentInterface,
    public IUITextureRequestResolver {
public:
    virtual ~ZGameUIManager() = 0;

    PAD(0x78);
    TEntityRef<ZGameUIManagerEntity> m_pGameUIManagerEntity; // 0x88
    PAD(0x10); // 0x98
    TArray<IDisplayControllerBase*> m_DisplayControllers; // 0xA8
};