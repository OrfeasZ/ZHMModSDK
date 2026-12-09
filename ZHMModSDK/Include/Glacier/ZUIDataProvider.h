#pragma once

#include <Common.h>

class ZUIDataProvider {
public:
    virtual ~ZUIDataProvider() = 0;
    virtual void ZUIDataProvider_unk0() = 0;
    virtual void ZUIDataProvider_unk1() = 0;

    PAD(0x38); // 0x8
};