#pragma once

#include "ZEntity.h"

class ZUINavigationNodeBase : public ZEntityImpl {
public:
    PAD(0x48);
};

class ZMenuPageControllerBase : public ZUINavigationNodeBase {
public:
    PAD(0x90);
};

class IDisplayControllerBase {
public:
    virtual void IDisplayControllerBase_Unk0() = 0;
};

class ZContractStartBase {
public:
    virtual ~ZContractStartBase() = default;

    bool m_bUnknown;            // 0x08
    ZDynamicObject m_Unknown;   // 0x10
};

class ZDynamicPageController :
    public ZMenuPageControllerBase,
    public IDisplayControllerBase,
    public ZContractStartBase {
public:
    PAD(0xEC); // 0x118
    ZRuntimeResourceID m_ridTemplate; // 0x204
    ZString m_sTemplatePath; // 0x210
};

class ZPageController {
public:
    virtual ~ZPageController() = 0;

private:
    PAD(0x118); // 0x8
};

static_assert(sizeof(ZPageController) == 0x120);

class ZPageControllerEntity :
    public ZMenuPageControllerBase,
    public IDisplayControllerBase,
    public ZContractStartBase,
    public ZPageController {
    PAD(0xC8); // 0x238
};