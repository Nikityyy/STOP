#include "pch.h"
#include "App.xaml.h"
#include "MainWindow.xaml.h"
#include "OverlayWindow.xaml.h"
#include "ShutdownManager.h"
#include <winrt/Windows.ApplicationModel.Activation.h> 
#include <winrt/Microsoft.Windows.AppLifecycle.h>

using namespace winrt;
using namespace Microsoft::UI::Xaml;

namespace winrt::STOP::implementation
{
    App::App()
    {
        InitializeComponent();
    }

    void App::OnLaunched(LaunchActivatedEventArgs const& args)
    {
        ::STOP_Logic::ShutdownManager::Initialize();

        m_window = make<MainWindow>();

        bool isStartup = false;

        auto activatedArgs = Microsoft::Windows::AppLifecycle::AppInstance::GetCurrent().GetActivatedEventArgs();
        if (activatedArgs.Kind() == Microsoft::Windows::AppLifecycle::ExtendedActivationKind::StartupTask)
        {
            isStartup = true;
        }

        auto uwpArgs = args.UWPLaunchActivatedEventArgs();
        if (uwpArgs && uwpArgs.Kind() == Windows::ApplicationModel::Activation::ActivationKind::StartupTask)
        {
            isStartup = true;
        }

        if (::STOP_Logic::ShutdownManager::IsStartupLaunch())
        {
            isStartup = true;
        }

        if (!isStartup)
        {
            m_window.Activate();
        }

        ::STOP_Logic::ShutdownManager::OnTriggerShutdownSequence = [this]()
            {
                if (!m_window) return;

                m_window.DispatcherQueue().TryEnqueue([this]()
                    {
                        if (m_overlay == nullptr) {
                            m_overlay = make<OverlayWindow>();
                            m_overlay.Activate();

                            if (m_window) {
                                m_window.Close();
                                m_window = nullptr;
                            }
                        }
                    });
            };
    }
}