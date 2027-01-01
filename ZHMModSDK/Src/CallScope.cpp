#include "CallScope.h"

#include <utility>
#include <vector>

static thread_local size_t g_CallDepth = 0;
static thread_local bool g_HasPendingActions = false;
static thread_local std::vector<std::function<void()>> g_PendingActions;

void CallScope::Enter(SRWLOCK& p_Lock) {
    AcquireSRWLockShared(&p_Lock);
    ++g_CallDepth;
}

void CallScope::Leave(SRWLOCK& p_Lock) {
    ReleaseSRWLockShared(&p_Lock);
    --g_CallDepth;

    if (g_CallDepth != 0 || !g_HasPendingActions)
        return;

    g_HasPendingActions = false;

    for (const auto& s_Action : std::exchange(g_PendingActions, {}))
        s_Action();
}

void CallScope::RunOutside(std::function<void()> p_Action) {
    if (g_CallDepth == 0) {
        p_Action();
        return;
    }

    g_PendingActions.push_back(std::move(p_Action));
    g_HasPendingActions = true;
}
