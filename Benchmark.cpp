#include "Benchmark.h"
#include "EventFilter.h"
#include "FolderWatcher.h"
#include "PollingWatcher.h"
#include "Logger.h"
#include <windows.h>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>

namespace fs = std::filesystem;

static double NowMs() {
    LARGE_INTEGER f, t;
    QueryPerformanceFrequency(&f);
    QueryPerformanceCounter(&t);
    return t.QuadPart * 1000.0 / f.QuadPart;
}

static double CpuMs() {   // процесорний час процесу (ядро + користувач), мс
    FILETIME c, e, k, u;
    GetProcessTimes(GetCurrentProcess(), &c, &e, &k, &u);
    ULARGE_INTEGER kk, uu;
    kk.LowPart = k.dwLowDateTime; kk.HighPart = k.dwHighDateTime;
    uu.LowPart = u.dwLowDateTime; uu.HighPart = u.dwHighDateTime;
    return (kk.QuadPart + uu.QuadPart) / 10000.0;
}

static void CreateTestFile(const fs::path& p) { std::ofstream(p) << "x"; }

static void RunCase(const wchar_t* name, const fs::path& dir, bool useEvents,
    DWORD interval, int idleSec, int iterations) {
    Logger log;
    log.SetQuiet(true);
    EventFilter filter(kAllEvents, {});
    HANDLE stop = CreateEventW(nullptr, TRUE, FALSE, nullptr);

    std::unique_ptr<FolderWatcher> ew;
    std::unique_ptr<PollingWatcher> pw;
    bool ok;
    if (useEvents) {
        ew = std::make_unique<FolderWatcher>(dir.wstring(), true, filter, log, stop);
        ok = ew->Start();
    }
    else {
        pw = std::make_unique<PollingWatcher>(dir.wstring(), true, filter, log, stop, interval);
        ok = pw->Start();
    }
    if (!ok) { CloseHandle(stop); return; }

    // 1) навантаження на CPU, поки в папці нічого не відбувається
    Sleep(500);
    double cpu0 = CpuMs(), w0 = NowMs();
    Sleep(idleSec * 1000);
    double cpu = (CpuMs() - cpu0) / (NowMs() - w0) * 100.0;

    // 2) затримка між створенням файлу і першою зареєстрованою подією
    double sum = 0;
    int got = 0;
    for (int i = 0; i < iterations; ++i) {
        size_t before = log.Count();
        double t0 = NowMs();
        CreateTestFile(dir / ((useEvents ? L"e_" : L"p_") + std::to_wstring(i) + L".tmp"));
        while (log.Count() == before && NowMs() - t0 < 3000) Sleep(0);
        if (log.Count() != before) { sum += NowMs() - t0; ++got; }
        Sleep(50 + (i * 137) % 950);   // різні паузи, щоб не потрапляти в такт polling
    }

    std::wcout << std::left << std::setw(32) << name << std::right
        << std::setw(10) << cpu << std::setw(16) << (got ? sum / got : 0.0)
        << std::setw(12) << iterations - got << L"\n";

    SetEvent(stop);
    if (ew) ew->Join();
    if (pw) pw->Join();
    CloseHandle(stop);
}

void RunBenchmark(int fileCount, int idleSec, int iterations) {
    fs::path dir = fs::temp_directory_path() / L"FolderMonitorBench";
    fs::remove_all(dir);
    fs::create_directory(dir);
    std::wcout << L"Підготовка: створюю " << fileCount << L" файлів у " << dir.wstring() << L"\n";
    for (int i = 0; i < fileCount; ++i)
        CreateTestFile(dir / (L"file_" + std::to_wstring(i) + L".dat"));
    Sleep(1000);

    std::wcout << L"Вимірювання (приблизно 1 хвилина)...\n\n"
        << std::left << std::setw(32) << L"Метод" << std::right
        << std::setw(10) << L"CPU, %" << std::setw(16) << L"Сер. затр., мс"
        << std::setw(12) << L"Пропущено" << L"\n" << std::fixed << std::setprecision(2);
    RunCase(L"Events (ReadDirectoryChangesW)", dir, true, 0, idleSec, iterations);
    RunCase(L"Polling 1000 ms", dir, false, 1000, idleSec, iterations);

    fs::remove_all(dir);
}