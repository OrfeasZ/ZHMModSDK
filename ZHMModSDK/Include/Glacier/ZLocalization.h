#pragma once

#include "IComponentInterface.h"
#include "ZResource.h"

class ZTextListData {
public:
    THashMap<int32_t, ZString, TDefaultHashMapPolicy<int32_t>> m_Map;
};

class ZUIText : public IComponentInterface {
public:
    THashMap<uint64_t, TResourcePtr<ZTextListData>, TDefaultHashMapPolicy<uint64_t>> m_textListMap;
    ZMutex m_textListMapMutex;
};
