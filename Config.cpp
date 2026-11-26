#include "Config.h"
#include "EventFilter.h"
#include "Utils.h"
#include <windows.h>
#include <iostream>
#include <cstdlib>

static std::wstring ExeDir() {
    wchar_t p[MAX_PATH];
    GetModuleFileNameW(nullptr, p, MAX_PATH);
    std::wstring s = p;
    return s.substr(0, s.find_last_of(L'\\'));
}

static std::wstring NormalizeFolder(std::wstring f) {
    while (f.size() > 3 && (f.back() == L'\\' || f.back() == L'/')) f.pop_back();
    return f;
}

static unsigned ParseEventMask(const std::wstring& list) {
    unsigned mask = 0;
    for (const auto& tok : Split(list, L',')) {
        std::wstring t = ToLower(tok);
        if (t == L"created")       mask |= static_cast<unsigned>(EventType::Created);
        else if (t == L"deleted")  mask |= static_cast<unsigned>(EventType::Deleted);
        else if (t == L"modified") mask |= static_cast<unsigned>(EventType::Modified);
        else if (t == L"renamed")  mask |= static_cast<unsigned>(EventType::Renamed);
        else if (t == L"all")      mask = kAllEvents;
    }
    return mask ? mask : kAllEvents;
}

static std::vector<std::wstring> ParseExtensions(const std::wstring& list) {
    std::vector<std::wstring> out;
    for (auto e : Split(list, L',')) {
        e = ToLower(e);
        if (e[0] != L'.') e = L"." + e;
        out.push_back(e);
    }
    return out;
}

static std::wstring ReadIni(const std::wstring& file, const wchar_t* key) {
    wchar_t buf[2048];
    GetPrivateProfileStringW(L"Monitor", key, L"", buf, 2048, file.c_str());
    return Trim(buf);
}

static void LoadIni(Config& cfg, const std::wstring& iniPath) {
    // GetPrivateProfileString шукаЇ файл без повного шл€ху у каталоз≥ Windows,
    // тому перетворюЇмо шл€х на повний
    wchar_t full[MAX_PATH];
    if (!GetFullPathNameW(iniPath.c_str(), MAX_PATH, full, nullptr)) return;
    if (GetFileAttributesW(full) == INVALID_FILE_ATTRIBUTES) return;

    std::wstring ini = full;
    std::wstring v;
    if (!(v = ReadIni(ini, L"Folders")).empty()) {
        cfg.folders.clear();
        for (const auto& f : Split(v, L';')) cfg.folders.push_back(NormalizeFolder(f));
    }
    cfg.recursive = GetPrivateProfileIntW(L"Monitor", L"Recursive", 1, ini.c_str()) != 0;
    if (!(v = ReadIni(ini, L"Events")).empty())     cfg.eventMask = ParseEventMask(v);
    if (!(v = ReadIni(ini, L"Extensions")).empty()) cfg.extensions = ParseExtensions(v);
    if (!(v = ReadIni(ini, L"LogFile")).empty())    cfg.logFile = v;
}

Config BuildConfig(int argc, wchar_t* argv[]) {
    Config cfg;

    // крок 1: шл€х до ini (параметр --ini або monitor.ini поруч з .exe)
    std::wstring iniPath = ExeDir() + L"\\monitor.ini";
    for (int i = 1; i + 1 < argc; ++i)
        if (std::wstring(argv[i]) == L"--ini") iniPath = argv[i + 1];
    LoadIni(cfg, iniPath);

    // крок 2: аргументи командного р€дка мають вищий пр≥оритет за ini
    bool foldersFromArgs = false;
    auto addFolder = [&](const std::wstring& f) {
        if (!foldersFromArgs) { cfg.folders.clear(); foldersFromArgs = true; }
        cfg.folders.push_back(NormalizeFolder(f));
        };
    auto next = [&](int& i) -> std::wstring { return (i + 1 < argc) ? argv[++i] : L""; };

    for (int i = 1; i < argc; ++i) {
        std::wstring a = argv[i];
        if (a == L"--ini")                         next(i);
        else if (a == L"--folder" || a == L"-f")   addFolder(next(i));
        else if (a == L"--recursive")              cfg.recursive = (next(i) != L"0");
        else if (a == L"--events")                 cfg.eventMask = ParseEventMask(next(i));
        else if (a == L"--ext")                    cfg.extensions = ParseExtensions(next(i));
        else if (a == L"--log")                    cfg.logFile = next(i);
        else if (a == L"--mode")                   cfg.mode = ToLower(next(i));
        else if (a == L"--interval")               cfg.pollInterval = (unsigned)_wtoi(next(i).c_str());
        else if (a == L"--help" || a == L"-h")     cfg.showHelp = true;
        else if (!a.empty() && a[0] != L'-')       addFolder(a);   // папка без прапорц€
    }
    return cfg;
}

void PrintHelp() {
    std::wcout <<
        L"FolderMonitor - мон≥торинг зм≥н у папках (Windows)\n\n"
        L"¬икористанн€:\n"
        L"  FolderMonitor.exe [шл€х] [параметри]\n\n"
        L"ѕараметри (перекривають значенн€ з monitor.ini):\n"
        L"  -f, --folder <шл€х>     папка дл€ спостереженн€ (можна к≥лька раз≥в)\n"
        L"  --recursive <0|1>       спостер≥гати за п≥дпапками (за замовчуванн€м 1)\n"
        L"  --events <список>       created,deleted,modified,renamed або all\n"
        L"  --ext <список>          розширенн€, наприклад .txt,.docx\n"
        L"  --log <файл>            CSV-журнал (за замовчуванн€м events.csv)\n"
        L"  --mode <watch|poll|benchmark> режим роботи\n"
        L"  --interval <мс>         ≥нтервал опитуванн€ дл€ режиму poll (1000)\n"
        L"  --ini <файл>            ≥нший конф≥гурац≥йний файл\n"
        L"  -h, --help              ц€ дов≥дка\n";
}