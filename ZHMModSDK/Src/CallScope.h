#pragma once

#include <Windows.h>
#include <chrono>
#include <functional>
#include <thread>

// The calls to hooks and event listeners that the current thread is in. Each of them holds a shared lock, so
// anything that needs one of those locks exclusively has to wait until the thread has left them.
class CallScope {
public:
    static void Enter(SRWLOCK& p_Lock);
    static void Leave(SRWLOCK& p_Lock);

    // Calls the function until it acquires a lock exclusively. A thread that waits inside the lock itself would keep
    // out new shared owners, including one that already owns the lock and enters it again in a nested call.
    template <class TryLock>
    static void AcquireExclusive(TryLock p_TryLock) {
        while (!p_TryLock())
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }

    static void AcquireExclusive(SRWLOCK& p_Lock) {
        AcquireExclusive([&] { return TryAcquireSRWLockExclusive(&p_Lock) != 0; });
    }

    // Runs the action on this thread once it is in none of these calls, which can be right away.
    static void RunOutside(std::function<void()> p_Action);
};
