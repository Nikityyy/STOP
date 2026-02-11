#include "pch.h"
#include "ShutdownManager.h"
#include <winrt/Windows.ApplicationModel.h>

using namespace winrt;
using namespace Windows::Storage;
using namespace Windows::Foundation;
using namespace Windows::ApplicationModel;

namespace STOP_Logic
{
    ApplicationDataContainer ShutdownManager::LocalSettings()
    {
        return ApplicationData::Current().LocalSettings();
    }

    void ShutdownManager::Initialize()
    {
        auto settings = LocalSettings().Values();
        if (!settings.HasKey(L"StopTime"))
        {
            long long ticks = 22 * 3600 * 10000000LL;
            settings.Insert(L"StopTime", box_value(ticks));
        }
    }

    TimeSpan ShutdownManager::GetStopTime() {
        auto val = unbox_value<long long>(LocalSettings().Values().Lookup(L"StopTime"));
        return TimeSpan{ val };
    }

    void ShutdownManager::SetStopTime(TimeSpan time) {
        LocalSettings().Values().Insert(L"StopTime", box_value(time.count()));
    }

    bool ShutdownManager::GetStartWithWindows() {
        auto values = LocalSettings().Values();
        if (values.HasKey(L"StartWithWindows"))
            return unbox_value<bool>(values.Lookup(L"StartWithWindows"));
        return false;
    }

    void ShutdownManager::SetStartWithWindows(bool enable) {
        LocalSettings().Values().Insert(L"StartWithWindows", box_value(enable));
        RegisterStartup(enable);
    }

    void ShutdownManager::CheckTimeAndEnforce()
    {
        auto now = std::chrono::system_clock::now();
        time_t tt = std::chrono::system_clock::to_time_t(now);
        tm local_tm;
        localtime_s(&local_tm, &tt);

        long long currentTicks = (local_tm.tm_hour * 3600 + local_tm.tm_min * 60 + local_tm.tm_sec) * 10000000LL;
        long long targetTicks = GetStopTime().count();

        if (currentTicks >= targetTicks && currentTicks < targetTicks + (60 * 10000000LL))
        {
            if (OnTriggerShutdownSequence) OnTriggerShutdownSequence();
        }
    }

    void ShutdownManager::ExecuteShutdown() {
        system("shutdown /s /f /t 0");
    }

    winrt::fire_and_forget ShutdownManager::RegisterStartup(bool enable) {
        try {
            StartupTask startupTask = co_await StartupTask::GetAsync(L"StopAppStartupId");
            if (enable) {
                co_await startupTask.RequestEnableAsync();
            }
            else {
                startupTask.Disable();
            }
        }
        catch (...) {
        }
    }

    bool ShutdownManager::IsStartupLaunch() {
        std::wstring cmdLine = GetCommandLineW();
        if (cmdLine.find(L"--startup") != std::wstring::npos) {
            return true;
        }
        return false;
    }
}