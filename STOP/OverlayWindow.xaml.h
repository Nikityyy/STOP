#pragma once
#include "OverlayWindow.g.h"
#include <winrt/Microsoft.UI.Dispatching.h>

namespace winrt::STOP::implementation
{
    struct OverlayWindow : OverlayWindowT<OverlayWindow>
    {
        OverlayWindow();

        void ShutdownNow_Click(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&);

    private:
        winrt::Microsoft::UI::Dispatching::DispatcherQueueTimer m_timer{ nullptr };
        int m_remainingSeconds{ 0 };
        HWND m_hwnd{ nullptr };

        void OnTick(winrt::Microsoft::UI::Dispatching::DispatcherQueueTimer const&, winrt::Windows::Foundation::IInspectable const&);
    };
}

namespace winrt::STOP::factory_implementation
{
    struct OverlayWindow : OverlayWindowT<OverlayWindow, implementation::OverlayWindow>
    {
    };
}