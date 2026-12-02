#include <windows.h>
#include <io.h>
#include <fcntl.h>
#include <cstdio>
#include <string>
#include <vector>
#include <cwchar>
#include "Utils.h"
#include "Logger.h"
#include "RegKey.h"
#include "CsvWriter.h"
#include "TestTreeGenerator.h"
#include "RegistrySearcher.h"

struct Options
{
    std::wstring root;
    std::wstring pattern;
    std::wstring outFile;
    unsigned maxDepth = 4;
    bool genTree = false;
    bool cyrillic = false;
    std::wstring runId;
    bool showHelp = false;
};

static void PrintUsage()
{
    std::fwprintf(stdout,
        L"Usage:\n"
        L"  Lab06.exe --gen-test-tree --run-id <ID> [--cyrillic]\n"
        L"  Lab06.exe --root <path> --pattern <text> [--max-depth N] [--out file.csv]\n"
        L"  Lab06.exe --help\n"
        L"\nAllowed root prefix: HKEY_CURRENT_USER\\Software\\OSiSP\\Lab06\\Student_008\n");
}

static std::wstring NormalizeRoot(const std::wstring& root)
{
    if (root.size() >= 4 && _wcsnicmp(root.c_str(), L"HKCU", 4) == 0)
        return L"HKEY_CURRENT_USER" + root.substr(4);
    if (root.size() >= 4 && _wcsnicmp(root.c_str(), L"HKLM", 4) == 0)
        return L"HKEY_LOCAL_MACHINE" + root.substr(4);
    return root;
}

static bool ParseArgs(int argc, wchar_t** argv, Options& o)
{
    for (int i = 1; i < argc; ++i)
    {
        std::wstring a = argv[i];
        auto next = [&](std::wstring& dst) -> bool {
            if (i + 1 >= argc) return false;
            dst = argv[++i];
            return true;
            };

        if (a == L"--help" || a == L"-h") o.showHelp = true;
        else if (a == L"--gen-test-tree") o.genTree = true;
        else if (a == L"--cyrillic") o.cyrillic = true;
        else if (a == L"--run-id") { if (!next(o.runId)) return false; }
        else if (a == L"--root") { if (!next(o.root)) return false; }
        else if (a == L"--pattern") { if (!next(o.pattern)) return false; }
        else if (a == L"--max-depth")
        {
            std::wstring s;
            if (!next(s)) return false;
            if (!ParseUInt(s, o.maxDepth)) return false;
        }
        else if (a == L"--out") { if (!next(o.outFile)) return false; }
        else
        {
            std::fwprintf(stderr, L"[ERROR] Unknown argument: %ls\n", a.c_str());
            return false;
        }
    }
    return true;
}

static bool ValidateRoot(const std::wstring& root)
{
    const std::wstring prefix = L"HKEY_CURRENT_USER\\Software\\OSiSP\\Lab06\\Student_008";
    if (root.size() < prefix.size())
        return false;
    if (_wcsnicmp(root.c_str(), prefix.c_str(), prefix.size()) != 0)
        return false;
    if (root.size() > prefix.size() && root[prefix.size()] != L'\\')
        return false;
    return true;
}

int wmain(int argc, wchar_t** argv)
{
    _setmode(_fileno(stdout), _O_U16TEXT);
    _setmode(_fileno(stderr), _O_U16TEXT);

    Options opt;
    if (!ParseArgs(argc, argv, opt))
    {
        PrintUsage();
        return 1;
    }

    if (opt.showHelp || argc == 1)
    {
        PrintUsage();
        return 0;
    }

    if (opt.genTree)
    {
        if (opt.runId.empty())
        {
            std::fwprintf(stderr, L"[ERROR] --gen-test-tree requires --run-id\n");
            return 1;
        }
        std::wstring rootPath;
        unsigned count = 0;
        if (!GenerateTestTree(opt.runId, 1776, opt.cyrillic, rootPath, count))
        {
            std::fwprintf(stderr,
                L"[ERROR] Failed to generate test tree for run-id=%ls\n", opt.runId.c_str());
            return 2;
        }
        std::fwprintf(stdout, L"Generated %u subkeys at %ls\n", count, rootPath.c_str());
        return 0;
    }

    if (opt.root.empty() || IsBlank(opt.pattern))
    {
        std::fwprintf(stderr, L"[ERROR] --root and non-blank --pattern are required\n");
        PrintUsage();
        return 1;
    }

    if (opt.maxDepth > 32)
    {
        std::fwprintf(stderr, L"[ERROR] --max-depth too large (max 32)\n");
        return 1;
    }

    opt.root = NormalizeRoot(opt.root);

    if (!ValidateRoot(opt.root))
    {
        std::fwprintf(stderr,
            L"[ERROR] Root is outside the allowed training area: %ls\n", opt.root.c_str());
        return 1;
    }

    if (opt.outFile.empty())
        opt.outFile = L"search_results.csv";

    std::wstring logId = opt.runId.empty() ? L"search" : opt.runId;
    std::wstring logPath = L"logs\\run_" + logId + L".log";

    Logger log;
    if (!log.Open(logPath))
    {
        std::fwprintf(stderr, L"[ERROR] Cannot open log file: %ls\n", logPath.c_str());
        return 3;
    }
    log.Event(L"APP_START",
        L"root=" + opt.root +
        L" pattern=" + opt.pattern +
        L" max_depth=" + std::to_wstring(opt.maxDepth));

    RegistrySearcher searcher(log);
    std::vector<SearchResult> results;
    if (!searcher.Search(opt.root, opt.pattern, opt.maxDepth, results))
    {
        log.Event(L"APP_END", L"status=FAIL");
        return 2;
    }

    CsvWriter csv;
    if (!csv.Open(opt.outFile))
    {
        std::fwprintf(stderr, L"[ERROR] Cannot open CSV: %ls\n", opt.outFile.c_str());
        log.Event(L"CSV_OPEN", L"status=FAIL file=" + opt.outFile);
        return 3;
    }
    csv.WriteRow({ L"full_path", L"matched_name", L"depth" });
    for (const auto& r : results)
        csv.WriteRow({ r.fullPath, r.name, std::to_wstring(r.depth) });
    csv.Close();

    if (csv.Failed())
    {
        log.Event(L"CSV_WRITE", L"status=FAIL file=" + opt.outFile);
        return 3;
    }
    log.Event(L"CSV_WRITE",
        L"file=" + opt.outFile + L" rows=" + std::to_wstring(results.size()));

    std::fwprintf(stdout, L"Found: %zu\n", results.size());
    std::fwprintf(stdout, L"Scanned: %u\n", searcher.LastScannedKeys());
    std::fwprintf(stdout, L"Elapsed: %.3f ms\n", searcher.LastElapsedMs());
    std::fwprintf(stdout, L"CSV: %ls\n", opt.outFile.c_str());

    if (log.Failed())
        return 3;

    log.Event(L"APP_END", L"status=OK");
    return 0;
}