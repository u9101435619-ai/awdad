#include "memory.h"
#include "esp.h"
#include "config.h"
#include "offsets.h"

#include <Windows.h>
#include <dwmapi.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cwchar>
#include <string>
#include <thread>
#include <chrono>

#pragma comment(lib, "dwmapi.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")

namespace {

struct OverlayState {
    HWND hwnd = nullptr;
    HWND target = nullptr;
    int width = 0;
    int height = 0;
    bool running = true;
};

OverlayState g_state;
Memory g_mem;
FortniteEsp g_esp(g_mem);

COLORREF ToColorRef(std::uint32_t argb) {
    const BYTE r = static_cast<BYTE>((argb >> 16) & 0xFF);
    const BYTE g = static_cast<BYTE>((argb >> 8) & 0xFF);
    const BYTE b = static_cast<BYTE>((argb >> 0) & 0xFF);
    return RGB(r, g, b);
}

void DrawLine(HDC hdc, int x1, int y1, int x2, int y2, COLORREF color, int thickness = 1) {
    HPEN pen = CreatePen(PS_SOLID, thickness, color);
    HGDIOBJ old = SelectObject(hdc, pen);
    MoveToEx(hdc, x1, y1, nullptr);
    LineTo(hdc, x2, y2);
    SelectObject(hdc, old);
    DeleteObject(pen);
}

void DrawRectOutline(HDC hdc, int left, int top, int right, int bottom, COLORREF color, int thickness = 1) {
    DrawLine(hdc, left, top, right, top, color, thickness);
    DrawLine(hdc, right, top, right, bottom, color, thickness);
    DrawLine(hdc, right, bottom, left, bottom, color, thickness);
    DrawLine(hdc, left, bottom, left, top, color, thickness);
}

void DrawCornerBox(HDC hdc, int left, int top, int right, int bottom, COLORREF color, int thickness = 1) {
    const int w = right - left;
    const int h = bottom - top;
    const int lenX = std::max(4, w / 4);
    const int lenY = std::max(4, h / 4);
    // top-left
    DrawLine(hdc, left, top, left + lenX, top, color, thickness);
    DrawLine(hdc, left, top, left, top + lenY, color, thickness);
    // top-right
    DrawLine(hdc, right, top, right - lenX, top, color, thickness);
    DrawLine(hdc, right, top, right, top + lenY, color, thickness);
    // bottom-left
    DrawLine(hdc, left, bottom, left + lenX, bottom, color, thickness);
    DrawLine(hdc, left, bottom, left, bottom - lenY, color, thickness);
    // bottom-right
    DrawLine(hdc, right, bottom, right - lenX, bottom, color, thickness);
    DrawLine(hdc, right, bottom, right, bottom - lenY, color, thickness);
}

void DrawTextLine(HDC hdc, int x, int y, const std::wstring& text, COLORREF color) {
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, color);
    HFONT font = CreateFontW(16, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        ANTIALIASED_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
    HGDIOBJ old = SelectObject(hdc, font);
    TextOutW(hdc, x, y, text.c_str(), static_cast<int>(text.size()));
    SelectObject(hdc, old);
    DeleteObject(font);
}

void UpdateOverlayPosition() {
    if (!g_state.target || !IsWindow(g_state.target)) return;
    RECT rect{};
    if (!GetWindowRect(g_state.target, &rect)) return;
    const int width = rect.right - rect.left;
    const int height = rect.bottom - rect.top;
    if (width <= 0 || height <= 0) return;
    g_state.width = width;
    g_state.height = height;
    SetWindowPos(g_state.hwnd, HWND_TOPMOST, rect.left, rect.top, width, height, SWP_NOACTIVATE | SWP_SHOWWINDOW);
}

void Render(HDC hdc) {
    RECT full{0, 0, g_state.width, g_state.height};
    HBRUSH bg = CreateSolidBrush(RGB(0, 0, 0));
    FillRect(hdc, &full, bg);
    DeleteObject(bg);

    const COLORREF enemy = ToColorRef(config::kColorEnemy);
    const COLORREF text = ToColorRef(config::kColorText);
    const COLORREF outline = ToColorRef(config::kColorOutline);

    if (!g_mem.IsAttached()) {
        DrawTextLine(hdc, 10, 10, L"[ESP] Waiting for Fortnite... (Admin + Borderless)", text);
        return;
    }

    g_esp.Update(g_state.width, g_state.height);
    const auto& items = g_esp.Items();

    wchar_t header[128];
    swprintf_s(header, L"[ESP] Players: %zu  |  END = Exit", items.size());
    DrawTextLine(hdc, 10, 10, header, text);

    if (offsets::GWorld == 0 || offsets::ViewProjection == 0) {
        DrawTextLine(hdc, 10, 32, L"Offsets fehlen: include/offsets.h aktualisieren (GWorld + ViewProjection).", enemy);
        return;
    }
    if (!g_esp.HasViewMatrix()) {
        DrawTextLine(hdc, 10, 32, L"ViewProjection konnte nicht gelesen werden (Offset pruefen).", enemy);
        return;
    }

    for (const auto& it : items) {
        const int left = static_cast<int>(it.left);
        const int right = static_cast<int>(it.right);
        const int top = static_cast<int>(it.top);
        const int bottom = static_cast<int>(it.bottom);

        if (config::kEnableBox) {
            if (config::kCornerBox) {
                DrawCornerBox(hdc, left - 1, top - 1, right + 1, bottom + 1, outline, 1);
                DrawCornerBox(hdc, left, top, right, bottom, enemy, 1);
            } else {
                DrawRectOutline(hdc, left - 1, top - 1, right + 1, bottom + 1, outline, 1);
                DrawRectOutline(hdc, left, top, right, bottom, enemy, 1);
            }
        }

        if (config::kEnableSnaplines) {
            DrawLine(hdc, g_state.width / 2, g_state.height, static_cast<int>(it.feetX), static_cast<int>(it.feetY), enemy, 1);
        }

        if (config::kEnableDistance) {
            wchar_t dist[64];
            swprintf_s(dist, L"%.0fm", it.distanceMeters);
            DrawTextLine(hdc, left, bottom + 2, dist, text);
        }
    }
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_PAINT: {
        PAINTSTRUCT ps{};
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc{}; GetClientRect(hwnd, &rc);
        const int w = rc.right - rc.left;
        const int h = rc.bottom - rc.top;
        if (w > 0 && h > 0) {
            HDC memDC = CreateCompatibleDC(hdc);
            HBITMAP memBmp = CreateCompatibleBitmap(hdc, w, h);
            HGDIOBJ oldBmp = SelectObject(memDC, memBmp);
            Render(memDC);
            BitBlt(hdc, 0, 0, w, h, memDC, 0, 0, SRCCOPY);
            SelectObject(memDC, oldBmp);
            DeleteObject(memBmp);
            DeleteDC(memDC);
        }
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_ERASEBKGND:
        return 1;
    case WM_DESTROY:
        g_state.running = false;
        PostQuitMessage(0);
        return 0;
    default:
        return DefWindowProcW(hwnd, msg, wParam, lParam);
    }
}

HWND CreateOverlayWindow(HINSTANCE hInstance, int width, int height) {
    const wchar_t* kClassName = L"V_FortniteEspOverlay";
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(GetStockObject(BLACK_BRUSH));
    wc.lpszClassName = kClassName;
    RegisterClassExW(&wc);

    HWND hwnd = CreateWindowExW(
        WS_EX_TOPMOST | WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
        kClassName, L"", WS_POPUP,
        0, 0, width, height,
        nullptr, nullptr, hInstance, nullptr);
    if (!hwnd) return nullptr;

    // Black = transparent (color key). Only drawn colors visible.
    SetLayeredWindowAttributes(hwnd, RGB(0, 0, 0), 255, LWA_COLORKEY);

    // Keep overlay non-interactive/click-through.
    LONG_PTR ex = GetWindowLongPtrW(hwnd, GWL_EXSTYLE);
    SetWindowLongPtrW(hwnd, GWL_EXSTYLE, ex | WS_EX_TRANSPARENT | WS_EX_LAYERED);

    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);
    return hwnd;
}

} // namespace

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, PWSTR, int) {
    if (!g_mem.Attach(config::kProcessName)) {
        MessageBoxW(nullptr,
            L"FortniteClient-Win64-Shipping.exe nicht gefunden.\n"
            L"Starte Fortnite zuerst und dann das ESP als Administrator.",
            L"Fortnite ESP", MB_ICONERROR | MB_OK);
        return 1;
    }

    g_state.target = g_mem.GameWindow();
    if (!g_state.target) g_state.target = FindWindowW(config::kWindowClass, nullptr);
    if (!g_state.target) {
        MessageBoxW(nullptr,
            L"Fortnite-Fenster nicht gefunden.\nBitte Borderless/Windowed verwenden.",
            L"Fortnite ESP", MB_ICONERROR | MB_OK);
        return 1;
    }

    RECT rect{};
    GetWindowRect(g_state.target, &rect);
    g_state.width = std::max(100L, rect.right - rect.left);
    g_state.height = std::max(100L, rect.bottom - rect.top);

    g_state.hwnd = CreateOverlayWindow(hInstance, g_state.width, g_state.height);
    if (!g_state.hwnd) {
        MessageBoxW(nullptr, L"Overlay-Fenster konnte nicht erstellt werden.", L"Fortnite ESP", MB_ICONERROR | MB_OK);
        return 1;
    }

    MSG msg{};
    while (g_state.running) {
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) { g_state.running = false; break; }
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        if (!g_state.running) break;

        if (GetAsyncKeyState(VK_END) & 1) { g_state.running = false; break; }

        if (!g_mem.IsAttached()) {
            g_mem.Attach(config::kProcessName);
        }
        if (!g_state.target || !IsWindow(g_state.target)) {
            g_mem.RefreshWindow();
            g_state.target = g_mem.GameWindow();
            if (!g_state.target) g_state.target = FindWindowW(config::kWindowClass, nullptr);
        }

        UpdateOverlayPosition();
        InvalidateRect(g_state.hwnd, nullptr, FALSE);

        std::this_thread::sleep_for(std::chrono::milliseconds(config::kLoopDelayMs));
    }

    if (g_state.hwnd) DestroyWindow(g_state.hwnd);
    g_mem.Detach();
    return 0;
}



