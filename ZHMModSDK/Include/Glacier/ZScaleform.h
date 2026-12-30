#pragma once

#include "IComponentInterface.h"
#include "TArray.h"
#include "../Scaleform.h"

class IScaleformGFxManager {
public:
    virtual ~IScaleformGFxManager() = 0;
    virtual void IScaleformGFxManager_Unk1() = 0;
    virtual void IScaleformGFxManager_Unk2() = 0;
    virtual bool GetIsMenuMode() const = 0;
    virtual bool GetIsMenuModeUnsafe() const = 0;
};

class ZScaleformMovie {
public:
    Scaleform::Ptr<Scaleform::GFx::Movie> m_pMovie;
};

class ZScaleformGFxManager : public IComponentInterface, public IScaleformGFxManager {
public:
    struct SPlayingMovie {
        ZScaleformMovie m_pMovie; // 0x0
        int64_t m_Unk; // 0x8
    };

    PAD(0xC0); // 0x10
    TArray<SPlayingMovie> m_aPlayingMovies; // 0xD0
};

struct SGFxMovieResource {
    byte* gfxData;
    int32_t gfxDataLength;
    TArray<ZString> imagesFilename;
    TArray<TArray<uint8_t>> imagesData;
};

class ZScaleformValue {
public:
    const char* GetString() const {
        Globals::ScaleformValueMutex->Lock();

        const char* pString;

        if ((static_cast<uint32_t>(m_Value.Type) & 0x40) != 0) {
            pString = *m_Value.mValue.pStringManaged;
        }
        else {
            pString = m_Value.mValue.pString;
        }

        Globals::ScaleformValueMutex->Unlock();

        return pString;
    }

    Scaleform::GFx::Value m_Value;
};
