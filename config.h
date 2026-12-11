#pragma once
#include <cstdint>
namespace config {
    inline constexpr const wchar_t* kProcessName = L"FortniteClient-Win64-Shipping.exe";
    inline constexpr const wchar_t* kWindowClass = L"UnrealWindow";
    inline constexpr bool kEnableBox = true;
    inline constexpr bool kEnableSnaplines = true;
    inline constexpr bool kEnableDistance = true;
    inline constexpr bool kCornerBox = false;
    inline constexpr bool kTeamCheck = true;
    inline constexpr float kMaxDistanceMeters = 350.0f; // 0 = unlimited
    inline constexpr int kLoopDelayMs = 5;
    inline constexpr std::uint32_t kColorEnemy = 0xFFFF3B3B; // ARGB
    inline constexpr std::uint32_t kColorText  = 0xFFFFFFFF;
    inline constexpr std::uint32_t kColorOutline = 0xFF101010; // nicht exakt schwarz (schwarz = transparent key)
}

