#pragma once
#include "pch.h"
#include <functional>
#include <winrt/Windows.Storage.h>
#include <winrt/Windows.Foundation.h>

namespace STOP_Logic
{
    class ShutdownManager
    {
    public:
        static void Initialize();
        static void CheckTimeAndEnforce();
        static void ExecuteShutdown();

        static void SetStopTime(winrt::Windows::Foundation::TimeSpan time);
        static winrt::Windows::Foundation::TimeSpan GetStopTime();

        static bool GetStartWithWindows();
        static void SetStartWithWindows(bool enable);
        static bool IsStartupLaunch();

        static winrt::Windows::Storage::ApplicationDataContainer LocalSettings();

        static inline std::function<void()> OnTriggerShutdownSequence;

    private:
        static winrt::fire_and_forget RegisterStartup(bool enable);
    };
}