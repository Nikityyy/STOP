#include "pch.h"
#include "SystemTrayManager.h"
#include <shellapi.h>
#include <commctrl.h>
#include "resource.h"

#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "comctl32.lib")

namespace STOP_Logic
{
    void SystemTrayManager::Initialize(HWND hwnd)
    {
        if (m_initialized) return;

        m_hwnd = hwnd;

        ZeroMemory(&m_nid, sizeof(m_nid));
        m_nid.cbSize = sizeof(NOTIFYICONDATA);
        m_nid.hWnd = hwnd;
        m_nid.uID = TRAY_ID;
        m_nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
        m_nid.uCallbackMessage = WM_TRAYICON;

        m_nid.hIcon = (HICON)LoadImage(GetModuleHandle(NULL), MAKEINTRESOURCE(IDI_ICON1), IMAGE_ICON, 0, 0, LR_DEFAULTSIZE | LR_SHARED);

        wcscpy_s(m_nid.szTip, L"STOP - Timer Running");

        Shell_NotifyIcon(NIM_ADD, &m_nid);

        SetWindowSubclass(hwnd, SubclassProc, 1, 0);

        m_initialized = true;
    }

    void SystemTrayManager::Cleanup()
    {
        if (m_initialized)
        {
            Shell_NotifyIcon(NIM_DELETE, &m_nid);
            RemoveWindowSubclass(m_hwnd, SubclassProc, 1);
            m_initialized = false;
        }
    }

    LRESULT CALLBACK SystemTrayManager::SubclassProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam, UINT_PTR uIdSubclass, DWORD_PTR dwRefData)
    {
        if (uMsg == WM_TRAYICON)
        {
            if (lParam == WM_LBUTTONDBLCLK)
            {
                if (OnRestoreWindow) OnRestoreWindow();
                return 0;
            }
            else if (lParam == WM_RBUTTONUP)
            {
                POINT pt;
                GetCursorPos(&pt);
                SetForegroundWindow(hWnd);

                HMENU hMenu = CreatePopupMenu();
                AppendMenu(hMenu, MF_STRING, 1, L"Open STOP");

                int cmd = TrackPopupMenu(hMenu, TPM_RETURNCMD | TPM_NONOTIFY, pt.x, pt.y, 0, hWnd, NULL);
                DestroyMenu(hMenu);

                if (cmd == 1 && OnRestoreWindow) OnRestoreWindow();
                return 0;
            }
        }
        return DefSubclassProc(hWnd, uMsg, wParam, lParam);
    }

    void SystemTrayManager::ShowTrayIcon() { if (!m_initialized) Initialize(m_hwnd); }
    void SystemTrayManager::HideTrayIcon() { Cleanup(); }
}