#include "pch.h"
#include "OverlayWindow.xaml.h"
#if __has_include("OverlayWindow.g.cpp")
#include "OverlayWindow.g.cpp"
#endif

#include "ShutdownManager.h"
#include <winrt/Microsoft.UI.Interop.h>
#include <winrt/Microsoft.UI.Windowing.h>
#include <microsoft.ui.xaml.window.h>
#include "resource.h"

using namespace winrt;
using namespace Microsoft::UI::Xaml;

namespace winrt::STOP::implementation
{
    OverlayWindow::OverlayWindow()
    {
        InitializeComponent();

        auto windowNative{ this->try_as<::IWindowNative>() };
        if (windowNative) windowNative->get_WindowHandle(&m_hwnd);

        if (m_hwnd)
        {
            LONG_PTR exStyle = ::GetWindowLongPtr(m_hwnd, GWL_EXSTYLE);
            exStyle |= WS_EX_TOOLWINDOW;
            exStyle &= ~WS_EX_APPWINDOW;
            ::SetWindowLongPtr(m_hwnd, GWL_EXSTYLE, exStyle);

            winrt::Microsoft::UI::WindowId windowId = winrt::Microsoft::UI::GetWindowIdFromWindow(m_hwnd);
            auto appWin = winrt::Microsoft::UI::Windowing::AppWindow::GetFromWindowId(windowId);

            if (appWin)
            {
                appWin.Resize({ 400, 350 });

                appWin.Closing([](auto const&, Microsoft::UI::Windowing::AppWindowClosingEventArgs const& args)
                    {
                        args.Cancel(true);
                    });

                auto overlapped = appWin.Presenter().try_as<winrt::Microsoft::UI::Windowing::OverlappedPresenter>();
                if (overlapped)
                {
                    overlapped.IsAlwaysOnTop(true);
                    overlapped.IsResizable(false);
                    overlapped.IsMaximizable(false);
                    overlapped.IsMinimizable(false);
                    overlapped.SetBorderAndTitleBar(false, false);
                }

                auto displayArea = winrt::Microsoft::UI::Windowing::DisplayArea::GetFromWindowId(windowId, winrt::Microsoft::UI::Windowing::DisplayAreaFallback::Primary);
                if (displayArea) {
                    auto workArea = displayArea.WorkArea();
                    appWin.Move({ workArea.Width - 420, workArea.Height - 370 });
                }
            }

            ::SetWindowPos(m_hwnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
        }

        m_remainingSeconds = 300;
        m_timer = Microsoft::UI::Dispatching::DispatcherQueue::GetForCurrentThread().CreateTimer();
        m_timer.Interval(std::chrono::seconds(1));
        m_timer.Tick({ this, &OverlayWindow::OnTick });
        m_timer.Start();
    }

    void OverlayWindow::OnTick(Microsoft::UI::Dispatching::DispatcherQueueTimer const&, Windows::Foundation::IInspectable const&)
    {
        m_remainingSeconds--;
        if (auto text = FinalCountdown())
        {
            int minutes = m_remainingSeconds / 60;
            int seconds = m_remainingSeconds % 60;
            wchar_t buffer[16];
            swprintf_s(buffer, L"%02d:%02d", minutes, seconds);
            text.Text(buffer);
        }

        if (m_remainingSeconds <= 0)
        {
            m_timer.Stop();
            ::STOP_Logic::ShutdownManager::ExecuteShutdown();
            return;
        }

        if (m_remainingSeconds % 5 == 0 && m_hwnd) {
            ::SetWindowPos(m_hwnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
        }
    }

    void OverlayWindow::ShutdownNow_Click(IInspectable const&, RoutedEventArgs const&)
    {
        ::STOP_Logic::ShutdownManager::ExecuteShutdown();
    }
}