#include "Logger.h"
#include <windows.h>
#include <iostream>
#include <iomanip>

std::wstring Timestamp() {
    SYSTEMTIME t;
    GetLocalTime(&t);
    wchar_t buf[32];
    swprintf_s(buf, L"%04d-%02d-%02d %02d:%02d:%02d.%03d",
        t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond, t.wMilliseconds);
    return buf;
}

static std::string ToUtf8(const std::wstring& w) {
    if (w.empty()) return "";
    int n = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), nullptr, 0, nullptr, nullptr);
    std::string s(n, '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), &s[0], n, nullptr, nullptr);
    return s;
}

bool Logger::Open(const std::wstring& csvPath) {
    std::lock_guard<std::mutex> lock(mtx_);
    bool isNew = (GetFileAttributesW(csvPath.c_str()) == INVALID_FILE_ATTRIBUTES);
    file_.open(csvPath.c_str(), std::ios::binary | std::ios::app);
    if (!file_.is_open()) return false;
    if (isNew)
        file_ << "\xEF\xBB\xBF" << "Time;Event;Path\n";
    return true;
}

void Logger::Log(const std::wstring& action, const std::wstring& path) {
    std::lock_guard<std::mutex> lock(mtx_);
    

    std::wstring ts = Timestamp();
    if (!quiet_)
        std::wcout << ts << L" | " << std::left << std::setw(12) << action
        << L" | " << path << L"\n";

    if (file_.is_open()) {
        std::wstring escaped;
        for (wchar_t c : path) { if (c == L'"') escaped += L'"'; escaped += c; }
        file_ << ToUtf8(ts) << ';' << ToUtf8(action) << ";\""
            << ToUtf8(escaped) << "\"\n";
        file_.flush();
    }
    ++count_;
}

void Logger::Info(const std::wstring& text) {
    if (quiet_) return;
    std::lock_guard<std::mutex> lock(mtx_);
    std::wcout << Timestamp() << L" | " << text << L"\n";
}