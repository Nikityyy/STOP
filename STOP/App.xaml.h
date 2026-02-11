#pragma once
#include "App.xaml.g.h"
#include "ShutdownManager.h"

namespace winrt::STOP::implementation
{
    struct App : AppT<App>
    {
        App();

        void OnLaunched(Microsoft::UI::Xaml::LaunchActivatedEventArgs const&);

    private:
        Microsoft::UI::Xaml::Window m_window{ nullptr };
        Microsoft::UI::Xaml::Window m_overlay{ nullptr };
    };
}