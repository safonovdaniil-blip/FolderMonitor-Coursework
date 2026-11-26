#pragma once
#include <string>
#include <fstream>
#include <mutex>
#include <atomic>

std::wstring Timestamp();

class Logger {
public:
    

    bool Open(const std::wstring& csvPath);
    void Log(const std::wstring& action, const std::wstring& path);
    void Info(const std::wstring& text);
    size_t Count() const { return count_; }
    void SetQuiet(bool q) { quiet_ = q; }               // без виводу в консоль
    

private:
    std::mutex mtx_;
    std::ofstream file_;
    std::atomic<size_t> count_{ 0 };
    bool quiet_ = false;
  
};