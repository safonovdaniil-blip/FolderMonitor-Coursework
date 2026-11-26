#include "PollingWatcher.h"

PollingWatcher::PollingWatcher(std::wstring folder, bool recursive, const EventFilter& filter,
    Logger& logger, HANDLE stopEvent, DWORD intervalMs)
    : folder_(std::move(folder)), recursive_(recursive), filter_(filter),
    logger_(logger), stopEvent_(stopEvent), intervalMs_(intervalMs) {
}

PollingWatcher::~PollingWatcher() { Join(); }

bool PollingWatcher::Start() {
    DWORD attr = GetFileAttributesW(folder_.c_str());
    if (attr == INVALID_FILE_ATTRIBUTES || !(attr & FILE_ATTRIBUTE_DIRECTORY)) {
        logger_.Info(L"Папку не знайдено: " + folder_);
        return false;
    }
    running_ = true;
    thread_ = std::thread(&PollingWatcher::Run, this);
    logger_.Info(L"Опитування: " + folder_ + L", інтервал " + std::to_wstring(intervalMs_) + L" мс");
    return true;
}

void PollingWatcher::Join() {
    if (thread_.joinable()) thread_.join();
}

void PollingWatcher::Run() {
    Snapshot prev = Scan();
    while (WaitForSingleObject(stopEvent_, intervalMs_) == WAIT_TIMEOUT) {
        Snapshot cur = Scan();
        Compare(prev, cur);
        prev = std::move(cur);
    }
    running_ = false;
}

PollingWatcher::Snapshot PollingWatcher::Scan() const {
    Snapshot s;
    ScanDir(folder_, L"", s);
    return s;
}

void PollingWatcher::ScanDir(const std::wstring& dir, const std::wstring& rel, Snapshot& out) const {
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileExW((dir + L"\\*").c_str(), FindExInfoBasic, &fd,
        FindExSearchNameMatch, nullptr, FIND_FIRST_EX_LARGE_FETCH);
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        std::wstring name = fd.cFileName;
        if (name == L"." || name == L"..") continue;

        std::wstring relPath = rel.empty() ? name : rel + L"\\" + name;
        bool isDir = (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;

        ULARGE_INTEGER size, wt;
        size.LowPart = fd.nFileSizeLow;        size.HighPart = fd.nFileSizeHigh;
        wt.LowPart = fd.ftLastWriteTime.dwLowDateTime;
        wt.HighPart = fd.ftLastWriteTime.dwHighDateTime;
        out[relPath] = { size.QuadPart, wt.QuadPart, isDir };

        bool isLink = (fd.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0;
        if (isDir && recursive_ && !isLink)
            ScanDir(dir + L"\\" + name, relPath, out);
    } while (FindNextFileW(h, &fd));
    FindClose(h);
}

void PollingWatcher::Report(const wchar_t* action, EventType type, const std::wstring& rel) {
    std::wstring full = folder_ + L"\\" + rel;
    if (filter_.Accepts(type, full)) logger_.Log(action, full);
}

void PollingWatcher::Compare(const Snapshot& oldS, const Snapshot& newS) {
    for (const auto& kv : newS) {
        auto it = oldS.find(kv.first);
        if (it == oldS.end())
            Report(L"CREATED", EventType::Created, kv.first);
        else if (!kv.second.isDir &&
            (kv.second.size != it->second.size || kv.second.writeTime != it->second.writeTime))
            Report(L"MODIFIED", EventType::Modified, kv.first);
    }
    for (const auto& kv : oldS)
        if (newS.find(kv.first) == newS.end())
            Report(L"DELETED", EventType::Deleted, kv.first);
}