#pragma once
#include <windows.h>
#include <stdexcept>
#include <string>

namespace hud161 {
struct Owner {
    DWORD pid;
    ULONGLONG created;

    std::wstring name(const wchar_t* suffix) const {
        return L"Local\\Shogun2PossessionHUD-" + std::to_wstring(pid) + L"-" +
               std::to_wstring(created) + L"-" + suffix;
    }
};
inline Owner identify(HANDLE process) {
    FILETIME created{}, exited{}, kernel{}, user{};
    const DWORD pid = GetProcessId(process);
    if (!pid || !GetProcessTimes(process, &created, &exited, &kernel, &user))
        throw std::runtime_error("Cannot identify HUD owner process");
    return {pid, (ULONGLONG(created.dwHighDateTime) << 32) | created.dwLowDateTime};
}
inline DWORD read_pid(const wchar_t* text) {
    const unsigned long pid = wcstoul(text, nullptr, 10);
    if (!pid || std::to_wstring(pid) != text)
        throw std::runtime_error("Invalid HUD owner PID");
    return pid;
}
inline DWORD wait_for_update(HANDLE owner, HANDLE timer, DWORD timeout = INFINITE) {
    HANDLE handles[]{owner,timer};
    return MsgWaitForMultipleObjectsEx(timer?2:1,handles,timeout,QS_ALLINPUT,MWMO_INPUTAVAILABLE);
}
enum class Startup { Ready, Exited, Timeout, WaitFailed };
inline Startup wait_for_ready(HANDLE child, HANDLE ready, DWORD timeout) {
    // Give process exit precedence when the child has both signaled and exited.
    HANDLE handles[]{child, ready};
    switch (WaitForMultipleObjects(2, handles, FALSE, timeout)) {
        case WAIT_OBJECT_0: return Startup::Exited;
        case WAIT_OBJECT_0 + 1: return Startup::Ready;
        case WAIT_TIMEOUT: return Startup::Timeout;
        default: return Startup::WaitFailed;
    }
}
}
