#pragma once
#include "pch.h"
#include <shellapi.h>
#include <functional>

namespace STOP_Logic
{
    class SystemTrayManager
    {
    public:
        static void Initialize(HWND hwnd);
        static void Cleanup();
        static void ShowTrayIcon();
        static void HideTrayIcon();

        static inline std::function<void()> OnRestoreWindow;
        static inline std::function<void()> OnExitApp;

    private:
        static LRESULT CALLBACK SubclassProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam, UINT_PTR uIdSubclass, DWORD_PTR dwRefData);

        static inline NOTIFYICONDATA m_nid{};
        static inline HWND m_hwnd = nullptr;
        static inline bool m_initialized = false;
        static constexpr UINT WM_TRAYICON = WM_USER + 1;
        static constexpr UINT TRAY_ID = 1001;
    };
}