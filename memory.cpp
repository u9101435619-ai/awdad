#include "memory.h"
#include <cstring>
#include <cwchar>

namespace {
struct EnumWindowData { DWORD pid = 0; HWND hwnd = nullptr; };
BOOL CALLBACK EnumWindowsProc(HWND hwnd, LPARAM lParam) {
    auto* data = reinterpret_cast<EnumWindowData*>(lParam);
    DWORD windowPid = 0;
    GetWindowThreadProcessId(hwnd, &windowPid);
    if (windowPid != data->pid) return TRUE;
    if (!IsWindowVisible(hwnd)) return TRUE;
    if (GetWindow(hwnd, GW_OWNER) != nullptr) return TRUE;
    data->hwnd = hwnd;
    return FALSE;
}
} // namespace

Memory::~Memory() { Detach(); }

bool Memory::Attach(const wchar_t* processName) {
    Detach();
    m_pid = FindProcessId(processName);
    if (!m_pid) return false;
    m_base = FindModuleBase(m_pid, processName);
    if (!m_base) return false;
    // Read-only handle (minimal access). Kein Inject, kein Schreiben.
    m_process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION | PROCESS_VM_READ, FALSE, m_pid);
    if (!m_process) { m_pid = 0; m_base = 0; return false; }
    m_window = FindMainWindowForPid(m_pid);
    return true;
}

void Memory::Detach() {
    if (m_process) { CloseHandle(m_process); m_process = nullptr; }
    m_pid = 0; m_base = 0; m_window = nullptr;
}

void Memory::RefreshWindow() {
    if (m_pid) m_window = FindMainWindowForPid(m_pid);
}

bool Memory::ReadRaw(std::uintptr_t address, void* buffer, std::size_t size) const {
    if (!m_process || !address || !buffer || !size) return false;
    SIZE_T bytesRead = 0;
    const BOOL ok = ReadProcessMemory(m_process, reinterpret_cast<LPCVOID>(address), buffer, size, &bytesRead);
    return ok && bytesRead == size;
}

DWORD Memory::FindProcessId(const wchar_t* processName) {
    DWORD pid = 0;
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snapshot == INVALID_HANDLE_VALUE) return 0;
    PROCESSENTRY32W entry{}; entry.dwSize = sizeof(entry);
    if (Process32FirstW(snapshot, &entry)) {
        do {
            if (_wcsicmp(entry.szExeFile, processName) == 0) { pid = entry.th32ProcessID; break; }
        } while (Process32NextW(snapshot, &entry));
    }
    CloseHandle(snapshot);
    return pid;
}

std::uintptr_t Memory::FindModuleBase(DWORD pid, const wchar_t* moduleName) {
    std::uintptr_t base = 0;
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, pid);
    if (snapshot == INVALID_HANDLE_VALUE) return 0;
    MODULEENTRY32W entry{}; entry.dwSize = sizeof(entry);
    if (Module32FirstW(snapshot, &entry)) {
        do {
            if (_wcsicmp(entry.szModule, moduleName) == 0) { base = reinterpret_cast<std::uintptr_t>(entry.modBaseAddr); break; }
        } while (Module32NextW(snapshot, &entry));
    }
    CloseHandle(snapshot);
    return base;
}

HWND Memory::FindMainWindowForPid(DWORD pid) {
    EnumWindowData data{pid, nullptr};
    EnumWindows(EnumWindowsProc, reinterpret_cast<LPARAM>(&data));
    return data.hwnd;
}

