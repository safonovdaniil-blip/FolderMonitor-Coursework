#pragma once
#include <windows.h>
#include <atomic>
#include <string>
#include <thread>
#include "EventFilter.h"
#include "Logger.h"

// Спостерігає за однією папкою у власному потоці
class FolderWatcher {
public:
    FolderWatcher(std::wstring folder, bool recursive, const EventFilter& filter,
        Logger& logger, HANDLE stopEvent);
    ~FolderWatcher();
    FolderWatcher(const FolderWatcher&) = delete;
    FolderWatcher& operator=(const FolderWatcher&) = delete;

    bool Start();                       // відкриває папку й запускає потік
    void Join();                        // чекає завершення потоку
    bool IsRunning() const { return running_; }

private:
    void Run();                         // цикл потоку
    void ProcessBuffer();               // розбір FILE_NOTIFY_INFORMATION

    std::wstring folder_;
    bool recursive_;
    const EventFilter& filter_;
    Logger& logger_;
    HANDLE stopEvent_;                  // спільна подія зупинки (Ctrl+C)
    HANDLE hDir_ = INVALID_HANDLE_VALUE;
    std::thread thread_;
    std::atomic<bool> running_{ false };
    alignas(DWORD) BYTE buffer_[64 * 1024];
};
