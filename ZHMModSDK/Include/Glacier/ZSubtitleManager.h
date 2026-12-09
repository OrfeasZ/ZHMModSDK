#pragma once

#include "ZDialogEvent.h"

class ISubtitlesPrioritizer;

class ZSubtitleManager : public IComponentInterface {
public:
    ISubtitlesPrioritizer* m_pSubtitlesPrioritizer; // 0x8
    ISubtitledPlayer* m_pPlayer; // 0x10
};
