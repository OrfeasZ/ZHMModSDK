#pragma once

#include "SLocalizedVideoData.h"

struct STimedSubtitle {
    float32 m_fTimeStart;
    float32 m_fTimeStop;
    ZString m_sSubtitle;
};

class ZTimedSubtitles {
public:
    TArray<STimedSubtitle> m_aTimedSubtitles;
    float32 m_fCurrentTime;
    int m_nLastIndex;
};

class ZLocalizedVideoSubtitler {
public:
    TResourcePtr<SLocalizedVideoData> m_pRTLocalizedVideoResource;
    ZTimedSubtitles m_Subtitles;
    ZString m_sCurrentSubtitle;
    float m_fSubtitleTimer;
};