#pragma once

#include "Common.h"
#include "Hooks.h"
#include "ZMutex.h"

class ZUpdateEventContainer {
public:
    PAD(0x50);
    ZMutex m_PendingMutex; // 0x50
    ZMutex m_UpdateMutex; // 0x80, held during updates
};

static_assert(offsetof(ZUpdateEventContainer, m_PendingMutex) == 0x50);
static_assert(offsetof(ZUpdateEventContainer, m_UpdateMutex) == 0x80);

class ZGameLoopManager {
public:
    virtual ~ZGameLoopManager() {}

public:
    PAD(0x50);
    ZUpdateEventContainer* m_pUpdateEventContainer; // 0x58

public:
    void RegisterFrameUpdate(
        const ZDelegate<void(const SGameUpdateEvent&)>& p_Delegate, int p_Priority, EUpdateMode p_UpdateMode
    ) {
        Hooks::ZUpdateEventContainer_AddDelegate->Call(m_pUpdateEventContainer, p_Delegate, p_Priority, p_UpdateMode);
    }

    void UnregisterFrameUpdate(
        const ZDelegate<void(const SGameUpdateEvent&)>& p_Delegate, int p_Priority, EUpdateMode p_UpdateMode
    ) {
        auto& s_PendingMutex = m_pUpdateEventContainer->m_PendingMutex;
        auto& s_UpdateMutex = m_pUpdateEventContainer->m_UpdateMutex;

        // The engine locks the pending mutex and then the update mutex here, but in the opposite order during updates,
        // which deadlocks when this runs on another thread. Own both before calling it.
        s_UpdateMutex.Lock();

        while (!s_PendingMutex.TryLock()) {
            s_UpdateMutex.Unlock();
            Sleep(1);
            s_UpdateMutex.Lock();
        }

        Hooks::ZUpdateEventContainer_RemoveDelegate->Call(
            m_pUpdateEventContainer, p_Delegate, p_Priority, p_UpdateMode
        );

        s_PendingMutex.Unlock();
        s_UpdateMutex.Unlock();
    }
};