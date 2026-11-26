#pragma once
#include <string>
#include <vector>

struct Config {
    std::vector<std::wstring> folders;
    bool recursive = true;
    unsigned eventMask = 15;               // усі події
    std::vector<std::wstring> extensions;  // порожньо = усі файли
    std::wstring logFile = L"events.csv";
    std::wstring mode = L"watch";          // watch | benchmark
    unsigned pollInterval = 1000;          // інтервал опитування, мс
    bool showHelp = false;
};

// 1) читає monitor.ini (за замовчуванням поруч з .exe), 2) застосовує аргументи
Config BuildConfig(int argc, wchar_t* argv[]);
void PrintHelp();
