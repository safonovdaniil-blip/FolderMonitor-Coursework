#include "FolderWatcher.h"

FolderWatcher::FolderWatcher(std::wstring folder, bool recursive, const EventFilter& filter,
    Logger& logger, HANDLE stopEvent)
    : folder_(std::move(folder)), recursive_(recursive), filter_(filter),
    logger_(logger), stopEvent_(stopEvent) {
}

FolderWatcher::~FolderWatcher() {
    Join();
    if (hDir_ != INVALID_HANDLE_VALUE) CloseHandle(hDir_);
}

bool FolderWatcher::Start() {
    hDir_ = CreateFileW(
        folder_.c_str(), FILE_LIST_DIRECTORY,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
        nullptr, OPEN_EXISTING,
        FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OVERLAPPED, nullptr);
    if (hDir_ == INVALID_HANDLE_VALUE) {
        logger_.Info(L"Не вдалося відкрити папку " + folder_ +
            L", код помилки: " + std::to_wstring(GetLastError()));
        return false;
    }
    running_ = true;
    thread_ = std::thread(&FolderWatcher::Run, this);
    logger_.Info(L"Моніторинг: " + folder_ + (recursive_ ? L" (з підпапками)" : L""));
    return true;
}

void FolderWatcher::Join() {
    if (thread_.joinable()) thread_.join();
}

void FolderWatcher::Run() {
    HANDLE ioEvent = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    OVERLAPPED ov = {};
    ov.hEvent = ioEvent;
    HANDLE waits[2] = { stopEvent_, ioEvent };
    const DWORD notify = FILE_NOTIFY_CHANGE_FILE_NAME | FILE_NOTIFY_CHANGE_DIR_NAME |
        FILE_NOTIFY_CHANGE_SIZE | FILE_NOTIFY_CHANGE_LAST_WRITE |
        FILE_NOTIFY_CHANGE_CREATION;

    while (true) {
        ResetEvent(ioEvent);
        DWORD bytes = 0;
        if (!ReadDirectoryChangesW(hDir_, buffer_, sizeof(buffer_), recursive_ ? TRUE : FALSE,
            notify, &bytes, &ov, nullptr)) {
            logger_.Info(L"Помилка ReadDirectoryChangesW (" + folder_ + L"): " +
                std::to_wstring(GetLastError()));
            break;
        }

        DWORD w = WaitForMultipleObjects(2, waits, FALSE, INFINITE);
        if (w == WAIT_OBJECT_0) {                       // сигнал зупинки
            CancelIoEx(hDir_, &ov);
            GetOverlappedResult(hDir_, &ov, &bytes, TRUE);  // дочекатися скасування запиту
            break;
        }

        if (!GetOverlappedResult(hDir_, &ov, &bytes, FALSE)) {
            logger_.Info(L"Спостереження за " + folder_ + L" припинено, код помилки: " +
                std::to_wstring(GetLastError()));
            break;
        }
        if (bytes == 0) {                               // переповнення буфера
            logger_.Info(L"УВАГА: переповнення буфера для " + folder_ + L", частину подій втрачено");
            continue;
        }
        ProcessBuffer();
    }

    CloseHandle(ioEvent);
    running_ = false;
}

void FolderWatcher::ProcessBuffer() {
    BYTE* ptr = buffer_;
    while (true) {
        auto* info = reinterpret_cast<FILE_NOTIFY_INFORMATION*>(ptr);
        std::wstring name(info->FileName, info->FileNameLength / sizeof(WCHAR));
        std::wstring fullPath = folder_ + L"\\" + name;
        if (filter_.Accepts(FromAction(info->Action), fullPath))
            logger_.Log(ActionToText(info->Action), fullPath);
        if (info->NextEntryOffset == 0) break;
        ptr += info->NextEntryOffset;
    }
}