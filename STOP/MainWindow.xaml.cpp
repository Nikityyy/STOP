#include "pch.h"
#include "MainWindow.xaml.h"
#if __has_include("MainWindow.g.cpp")
#include "MainWindow.g.cpp"
#endif

#include "SystemTrayManager.h"
#include "ShutdownManager.h"
#include <winrt/Microsoft.UI.Interop.h>
#include <winrt/Microsoft.UI.Windowing.h>
#include <microsoft.ui.xaml.window.h>
#include <winrt/Windows.UI.h>
#include "resource.h"

#include <filesystem>

using namespace winrt;
using namespace Microsoft::UI::Xaml;
using namespace Microsoft::UI::Xaml::Controls;

namespace winrt::STOP::implementation
{
    MainWindow::MainWindow()
    {
        InitializeComponent();

        auto windowNative{ this->try_as<::IWindowNative>() };
        HWND hwnd{ nullptr };
        if (windowNative) windowNative->get_WindowHandle(&hwnd);

        m_appWindow = this->AppWindow();

        HICON hIcon = (HICON)LoadImage(GetModuleHandle(NULL), MAKEINTRESOURCE(IDI_ICON1), IMAGE_ICON, 0, 0, LR_DEFAULTSIZE | LR_SHARED);
        if (hIcon)
        {
            auto iconId = Microsoft::UI::GetIconIdFromIcon(hIcon);
            m_appWindow.SetIcon(iconId);
            SendMessage(hwnd, WM_SETICON, ICON_BIG, (LPARAM)hIcon);
            SendMessage(hwnd, WM_SETICON, ICON_SMALL, (LPARAM)hIcon);
        }

        m_appWindow.Resize({ 500, 750 });
        m_appWindow.Title(L"STOP - Shutdown Timer");

        if (::STOP_Logic::ShutdownManager::IsStartupLaunch())
        {
            m_appWindow.Hide();
        }

        ::STOP_Logic::ShutdownManager::Initialize();
        ShutdownTimePicker().Time(::STOP_Logic::ShutdownManager::GetStopTime());
        StartupToggle().IsOn(::STOP_Logic::ShutdownManager::GetStartWithWindows());

        InitializeTrayLogic(hwnd);

        m_appWindow.Closing([this](auto const&, Microsoft::UI::Windowing::AppWindowClosingEventArgs const& args)
            {
                args.Cancel(true);
                m_appWindow.Hide();
            });

        m_timer = Microsoft::UI::Dispatching::DispatcherQueue::GetForCurrentThread().CreateTimer();
        m_timer.Interval(std::chrono::seconds(1));
        m_timer.Tick({ this, &MainWindow::OnTick });
        m_timer.Start();
    }

    MainWindow::~MainWindow()
    {
        ::STOP_Logic::SystemTrayManager::Cleanup();
    }

    void MainWindow::OnGridLoaded(IInspectable const&, RoutedEventArgs const&)
    {
        CheckFirstRun();
    }

    void MainWindow::InitializeTrayLogic(HWND hwnd)
    {
        ::STOP_Logic::SystemTrayManager::Initialize(hwnd);
        ::STOP_Logic::SystemTrayManager::OnRestoreWindow = [this]() {
            this->DispatcherQueue().TryEnqueue([this]() {
                wchar_t buffer[MAX_PATH];
                if (GetModuleFileName(NULL, buffer, MAX_PATH)) {
                    std::filesystem::path exePath(buffer);
                    std::error_code ec;
                    if (!std::filesystem::exists(exePath, ec)) {
                        ::STOP_Logic::SystemTrayManager::Cleanup();
                        Application::Current().Exit();
                        return;
                    }
                }

                m_appWindow.Show();
                auto windowNative{ this->try_as<::IWindowNative>() };
                HWND hwndRestored{ nullptr };
                windowNative->get_WindowHandle(&hwndRestored);
                SetForegroundWindow(hwndRestored);
                });
            };

        ::STOP_Logic::SystemTrayManager::OnExitApp = [this]() {
            this->DispatcherQueue().TryEnqueue([this]() {
                ::STOP_Logic::SystemTrayManager::Cleanup();
                Application::Current().Exit();
                });
            };
    }

    winrt::Windows::Foundation::IAsyncAction MainWindow::CheckFirstRun()
    {
        auto strong_this{ get_strong() };

        auto settings = ::STOP_Logic::ShutdownManager::LocalSettings().Values();
        if (!settings.HasKey(L"IsNotFirstRun"))
        {
            co_await winrt::resume_after(std::chrono::milliseconds(600));

            if (this->Content() && this->Content().XamlRoot())
            {
                ContentDialog dialog;
                dialog.XamlRoot(this->Content().XamlRoot());
                dialog.Title(box_value(L"Welcome to STOP"));
                dialog.Content(box_value(L"Would you like this app to start automatically when Windows starts?"));
                dialog.PrimaryButtonText(L"Yes");
                dialog.SecondaryButtonText(L"No");
                dialog.DefaultButton(ContentDialogButton::Primary);

                auto result = co_await dialog.ShowAsync();
                if (result == ContentDialogResult::Primary)
                {
                    StartupToggle().IsOn(true);
                    ::STOP_Logic::ShutdownManager::SetStartWithWindows(true);
                }
                settings.Insert(L"IsNotFirstRun", box_value(true));
            }
        }
    }

    void MainWindow::OnTick(Microsoft::UI::Dispatching::DispatcherQueueTimer const&, Windows::Foundation::IInspectable const&)
    {
        auto targetTime = ::STOP_Logic::ShutdownManager::GetStopTime();
        auto now = std::chrono::system_clock::now();
        time_t tt = std::chrono::system_clock::to_time_t(now);
        tm local_tm;
        localtime_s(&local_tm, &tt);

        long long currentSeconds = local_tm.tm_hour * 3600 + local_tm.tm_min * 60 + local_tm.tm_sec;
        long long targetSeconds = targetTime.count() / 10000000LL;
        long long diff = targetSeconds - currentSeconds;
        if (diff < 0) diff += 86400;

        int hours = (int)(diff / 3600), minutes = (int)((diff % 3600) / 60), seconds = (int)(diff % 60);
        wchar_t buffer[32];
        swprintf_s(buffer, L"%02d:%02d:%02d", hours, minutes, seconds);
        CountdownText().Text(buffer);

        ::STOP_Logic::ShutdownManager::CheckTimeAndEnforce();
    }

    void MainWindow::SaveSettings_Click(IInspectable const&, RoutedEventArgs const&)
    {
        ::STOP_Logic::ShutdownManager::SetStopTime(ShutdownTimePicker().Time());
        ::STOP_Logic::ShutdownManager::SetStartWithWindows(StartupToggle().IsOn());

        Windows::UI::Color greenColor{ 255, 50, 205, 50 };
        CountdownText().Foreground(Microsoft::UI::Xaml::Media::SolidColorBrush(greenColor));

        static auto restoreTimer = Microsoft::UI::Dispatching::DispatcherQueue::GetForCurrentThread().CreateTimer();
        restoreTimer.Interval(std::chrono::milliseconds(700));

        auto countdownUI = CountdownText();
        restoreTimer.Tick([countdownUI](auto const& timer, auto const&) {
            Windows::UI::Color originalRed{ 255, 255, 68, 68 };
            countdownUI.Foreground(Microsoft::UI::Xaml::Media::SolidColorBrush(originalRed));
            timer.Stop();
            });
        restoreTimer.Start();
    }

    void MainWindow::StartupToggle_Toggled(IInspectable const&, RoutedEventArgs const&)
    {
        ::STOP_Logic::ShutdownManager::SetStartWithWindows(StartupToggle().IsOn());
    }
}