#include "EventFilter.h"
#include "Utils.h"
#include <windows.h>

EventType FromAction(unsigned long action) {
    switch (action) {
    case FILE_ACTION_ADDED:   return EventType::Created;
    case FILE_ACTION_REMOVED: return EventType::Deleted;
    case FILE_ACTION_RENAMED_OLD_NAME:
    case FILE_ACTION_RENAMED_NEW_NAME: return EventType::Renamed;
    default:                  return EventType::Modified;
    }
}

const wchar_t* ActionToText(unsigned long action) {
    switch (action) {
    case FILE_ACTION_ADDED:            return L"CREATED";
    case FILE_ACTION_REMOVED:          return L"DELETED";
    case FILE_ACTION_MODIFIED:         return L"MODIFIED";
    case FILE_ACTION_RENAMED_OLD_NAME: return L"RENAMED_FROM";
    case FILE_ACTION_RENAMED_NEW_NAME: return L"RENAMED_TO";
    default:                           return L"UNKNOWN";
    }
}

EventFilter::EventFilter(unsigned mask, std::vector<std::wstring> extensions)
    : mask_(mask), exts_(std::move(extensions)) {
}

bool EventFilter::Accepts(EventType type, const std::wstring& path) const {
    if ((mask_ & static_cast<unsigned>(type)) == 0) return false;
    if (exts_.empty()) return true;

    size_t slash = path.find_last_of(L"\\/");
    size_t dot = path.find_last_of(L'.');
    if (dot == std::wstring::npos || (slash != std::wstring::npos && dot < slash))
        return false;   // у імені немає розширення (наприклад, папка)
    return std::find(exts_.begin(), exts_.end(), ToLower(path.substr(dot))) != exts_.end();
}