#pragma once
#include <string>
#include <vector>

enum class EventType : unsigned {
    Created = 1, Deleted = 2, Modified = 4, Renamed = 8
};
constexpr unsigned kAllEvents = 15;

// action: значення FILE_ACTION_* з WinAPI
EventType FromAction(unsigned long action);
const wchar_t* ActionToText(unsigned long action);

class EventFilter {
public:
    EventFilter(unsigned mask, std::vector<std::wstring> extensions);
    bool Accepts(EventType type, const std::wstring& path) const;
private:
    unsigned mask_;
    std::vector<std::wstring> exts_;   // у нижньому регістрі, з крапкою
};
