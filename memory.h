#pragma once
#include <Windows.h>
#include <TlHelp32.h>
#include <cstdint>
#include <optional>
#include <string>

class Memory {
public:
    Memory() = default;
    ~Memory();
    Memory(const Memory&) = delete;
    Memory& operator=(const Memory&) = delete;

    bool Attach(const wchar_t* processName);
    void Detach();

    bool IsAttached() const { return m_process != nullptr; }
    DWORD Pid() const { return m_pid; }
    std::uintptr_t Base() const { return m_base; }
    HWND GameWindow() const { return m_window; }
    void RefreshWindow();

    template <typename T>
    std::optional<T> Read(std::uintptr_t address) const {
        T value{};
        if (!ReadRaw(address, &value, sizeof(T))) return std::nullopt;
        return value;
    }

    bool ReadRaw(std::uintptr_t address, void* buffer, std::size_t size) const;

private:
    static DWORD FindProcessId(const wchar_t* processName);
    static std::uintptr_t FindModuleBase(DWORD pid, const wchar_t* moduleName);
    static HWND FindMainWindowForPid(DWORD pid);

    HANDLE m_process = nullptr;
    DWORD m_pid = 0;
    std::uintptr_t m_base = 0;
    HWND m_window = nullptr;
};
