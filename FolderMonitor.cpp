#include <windows.h>
#include <io.h>
#include <fcntl.h>
#include <iostream>
#include <memory>
#include <vector>
#include "Benchmark.h"
#include "Config.h"
#include "EventFilter.h"
#include "FolderWatcher.h"
#include "PollingWatcher.h"
#include "Logger.h"

static HANDLE g_stopEvent = nullptr;

BOOL WINAPI ConsoleHandler(DWORD type) {
    if (type == CTRL_C_EVENT || type == CTRL_CLOSE_EVENT) {
        SetEvent(g_stopEvent);
        return TRUE;
    }
    return FALSE;
}

int wmain(int argc, wchar_t* argv[]) {
    _setmode(_fileno(stdout), _O_U16TEXT);

    Config cfg = BuildConfig(argc, argv);
    if (cfg.showHelp) { PrintHelp(); return 0; }
    if (cfg.mode == L"benchmark") { RunBenchmark(10000, 20, 20); return 0; }
    if (cfg.mode != L"watch" && cfg.mode != L"poll") {
        std::wcout << L"Невідомий режим: " << cfg.mode << L"\n";
        return 1;
    }
    if (cfg.folders.empty()) {
        std::wcout << L"Не вказано папку. Запустіть з параметром --help\n";
        return 1;
    }

    Logger logger;
    if (!logger.Open(cfg.logFile))
        logger.Info(L"УВАГА: не вдалося відкрити журнал " + cfg.logFile);
    EventFilter filter(cfg.eventMask, cfg.extensions);

    g_stopEvent = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    SetConsoleCtrlHandler(ConsoleHandler, TRUE);

    std::vector<std::unique_ptr<FolderWatcher>> watchers;
    std::vector<std::unique_ptr<PollingWatcher>> pollers;
    for (const auto& folder : cfg.folders) {
        if (cfg.mode == L"watch") {
            auto w = std::make_unique<FolderWatcher>(folder, cfg.recursive, filter, logger, g_stopEvent);
            if (w->Start()) watchers.push_back(std::move(w));
        }
        else {
            auto p = std::make_unique<PollingWatcher>(folder, cfg.recursive, filter, logger,
                g_stopEvent, cfg.pollInterval);
            if (p->Start()) pollers.push_back(std::move(p));
        }
    }
    size_t total = watchers.size() + pollers.size();
    if (total == 0) {
        logger.Info(L"Жодну папку не вдалося відкрити");
        return 1;
    }
    logger.Info(L"Спостерігачів запущено: " + std::to_wstring(total) + L". Ctrl+C для виходу");

    WaitForSingleObject(g_stopEvent, INFINITE);

    SetEvent(g_stopEvent);
    for (auto& w : watchers) w->Join();
    for (auto& p : pollers)  p->Join();
    watchers.clear();
    pollers.clear();
    CloseHandle(g_stopEvent);

    logger.Info(L"Моніторинг завершено. Зареєстровано подій: " + std::to_wstring(logger.Count()));
    return 0;
}