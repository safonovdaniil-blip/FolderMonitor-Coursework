#pragma once
#include <windows.h>
#include <atomic>
#include <map>
#include <string>
#include <thread>
#include "EventFilter.h"
#include "Logger.h"

// Альтернативний спосіб: періодично порівнює знімки вмісту папки
class PollingWatcher {
public:
    PollingWatcher(std::wstring folder, bool recursive, const EventFilter& filter,
        Logger& logger, HANDLE stopEvent, DWORD intervalMs);
    ~PollingWatcher();
    PollingWatcher(const PollingWatcher&) = delete;
    PollingWatcher& operator=(const PollingWatcher&) = delete;

    bool Start();
    void Join();
    bool IsRunning() const { return running_; }

private:
    struct FileInfo { ULONGLONG size; ULONGLONG writeTime; bool isDir; };
    using Snapshot = std::map<std::wstring, FileInfo>;   // ключ: відносний шлях

    void Run();
    Snapshot Scan() const;
    void ScanDir(const std::wstring& dir, const std::wstring& rel, Snapshot& out) const;
    void Compare(const Snapshot& oldS, const Snapshot& newS);
    void Report(const wchar_t* action, EventType type, const std::wstring& rel);

    std::wstring folder_;
    bool recursive_;
    const EventFilter& filter_;
    Logger& logger_;
    HANDLE stopEvent_;
    DWORD intervalMs_;
    std::thread thread_;
    std::atomic<bool> running_{ false };
};
