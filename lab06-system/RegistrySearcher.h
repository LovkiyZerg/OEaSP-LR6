#pragma once
#include <windows.h>
#include <string>
#include <vector>
#include "Logger.h"

struct SearchResult
{
    std::wstring fullPath;
    std::wstring name;
    unsigned depth;
};

class RegistrySearcher
{
public:
    explicit RegistrySearcher(Logger& log);

    bool Search(const std::wstring& rootPath, const std::wstring& pattern,
        unsigned maxDepth, std::vector<SearchResult>& out);

    double LastElapsedMs() const;
    unsigned LastScannedKeys() const;

private:
    void SearchRecursive(HKEY parent, const std::wstring& parentPath,
        const std::wstring& pattern, unsigned depth,
        unsigned maxDepth, std::vector<SearchResult>& out);

    Logger& log_;
    double lastElapsedMs_;
    unsigned scannedKeys_;
};