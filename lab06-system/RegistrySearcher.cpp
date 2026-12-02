#include "RegistrySearcher.h"
#include "RegKey.h"
#include "Utils.h"
#include <vector>

RegistrySearcher::RegistrySearcher(Logger& log)
    : log_(log), lastElapsedMs_(0.0), scannedKeys_(0) {
}

double RegistrySearcher::LastElapsedMs() const { return lastElapsedMs_; }
unsigned RegistrySearcher::LastScannedKeys() const { return scannedKeys_; }

bool RegistrySearcher::Search(const std::wstring& rootPath, const std::wstring& pattern,
    unsigned maxDepth, std::vector<SearchResult>& out)
{
    out.clear();
    scannedKeys_ = 0;
    lastElapsedMs_ = 0.0;

    struct RootMap { HKEY h; const wchar_t* name; };
    static const RootMap kRoots[] = {
        { HKEY_CURRENT_USER,   L"HKEY_CURRENT_USER" },
        { HKEY_LOCAL_MACHINE,  L"HKEY_LOCAL_MACHINE" },
        { HKEY_CLASSES_ROOT,   L"HKEY_CLASSES_ROOT" },
        { HKEY_USERS,          L"HKEY_USERS" },
        { HKEY_CURRENT_CONFIG, L"HKEY_CURRENT_CONFIG" },
    };

    HKEY base = nullptr;
    std::wstring subPath;
    for (const auto& r : kRoots)
    {
        std::wstring prefix(r.name);
        if (rootPath.size() > prefix.size() &&
            _wcsnicmp(rootPath.c_str(), prefix.c_str(), prefix.size()) == 0 &&
            rootPath[prefix.size()] == L'\\')
        {
            base = r.h;
            subPath = rootPath.substr(prefix.size() + 1);
            break;
        }
    }

    if (base == nullptr)
    {
        log_.Event(L"REG_OPEN", L"status=FAIL reason=unknown_root");
        return false;
    }

    RegKey key;
    LSTATUS st = key.Open(base, subPath, KEY_READ);
    if (st != ERROR_SUCCESS)
    {
        log_.Event(L"REG_OPEN", L"status=FAIL code=" + std::to_wstring(st));
        PrintRegError(L"RegOpenKeyEx", L"open root", st);
        return false;
    }
    log_.Event(L"REG_OPEN", L"status=OK path=" + rootPath);

    LARGE_INTEGER freq, start, end;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&start);

    SearchRecursive(key.get(), rootPath, pattern, 0, maxDepth, out);

    QueryPerformanceCounter(&end);
    lastElapsedMs_ = 1000.0 * static_cast<double>(end.QuadPart - start.QuadPart)
        / static_cast<double>(freq.QuadPart);

    log_.Event(L"SEARCH_DONE",
        L"found=" + std::to_wstring(out.size()) +
        L" scanned=" + std::to_wstring(scannedKeys_) +
        L" elapsed_ms=" + std::to_wstring(static_cast<unsigned>(lastElapsedMs_)));
    return true;
}

void RegistrySearcher::SearchRecursive(HKEY parent, const std::wstring& parentPath,
    const std::wstring& pattern, unsigned depth,
    unsigned maxDepth, std::vector<SearchResult>& out)
{
    if (depth >= maxDepth)
        return;

    DWORD subKeys = 0;
    DWORD maxSubKeyLen = 0;
    LSTATUS st = RegQueryInfoKeyW(parent, nullptr, nullptr, nullptr, &subKeys,
        &maxSubKeyLen, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr);
    if (st != ERROR_SUCCESS)
    {
        log_.Event(L"REG_QUERY",
            L"status=FAIL code=" + std::to_wstring(st) + L" path=" + parentPath);
        return;
    }

    std::vector<WCHAR> nameBuffer(maxSubKeyLen + 1);

    for (DWORD i = 0; i < subKeys; ++i)
    {
        DWORD nameLen = static_cast<DWORD>(nameBuffer.size());
        st = RegEnumKeyExW(parent, i, nameBuffer.data(), &nameLen,
            nullptr, nullptr, nullptr, nullptr);

        if (st == ERROR_MORE_DATA)
        {
            log_.Event(L"REG_ENUM",
                L"status=MORE_DATA index=" + std::to_wstring(i) +
                L" required=" + std::to_wstring(nameLen) +
                L" path=" + parentPath);
            continue;
        }
        if (st != ERROR_SUCCESS)
        {
            log_.Event(L"REG_ENUM",
                L"status=FAIL code=" + std::to_wstring(st) +
                L" index=" + std::to_wstring(i) +
                L" path=" + parentPath);
            continue;
        }

        ++scannedKeys_;
        std::wstring name(nameBuffer.data(), nameLen);
        std::wstring fullPath = parentPath + L"\\" + name;

        if (ContainsNoCase(name, pattern))
        {
            SearchResult r;
            r.fullPath = fullPath;
            r.name = name;
            r.depth = depth + 1;
            out.push_back(r);
            log_.Event(L"REG_MATCH", L"path=" + fullPath);
        }

        if (depth + 1 < maxDepth)
        {
            RegKey child;
            LSTATUS ost = child.Open(parent, name, KEY_READ);
            if (ost != ERROR_SUCCESS)
            {
                log_.Event(L"REG_OPEN",
                    L"status=FAIL code=" + std::to_wstring(ost) +
                    L" path=" + fullPath);
                continue;
            }
            SearchRecursive(child.get(), fullPath, pattern, depth + 1, maxDepth, out);
        }
    }
}