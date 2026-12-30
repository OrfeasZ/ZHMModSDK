#pragma once

#include "ZResource.h"

struct SLocalizedVideoData {
    TArray<ZString> AudioLanguages; // 0x0
    TArray<ZRuntimeResourceID> VideoRidsPerAudioLanguage; // 0x18
    TArray<ZString> SubtitleLanguages; // 0x30
    TArray<ZString> SubtitleMarkupsPerLanguage; // 0x48
};
