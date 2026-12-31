#pragma once

#include <Windows.h>
#include <functional>

// The calls to hooks and event listeners that the current thread is in. Each of them holds a shared lock, so
// anything that needs one of those locks exclusively has to wait until the thread has left them.
class CallScope {
public:
    static void Enter(SRWLOCK& p_Lock);
    static void Leave(SRWLOCK& p_Lock);

    // Runs the action on this thread once it is in none of these calls, which can be right away.
    static void RunOutside(std::function<void()> p_Action);
};
