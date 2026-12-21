#pragma once

#include "ZLocalizedVideoSubtitler.h"
#include "ZPageController.h"

class ZVideoPageControllerEntity : public ZPageControllerEntity {
public:
    PAD(0x90); // 0x300
    ZLocalizedVideoSubtitler m_Subtitler; // 0x390
};