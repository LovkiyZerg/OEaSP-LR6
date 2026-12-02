#include "TestTreeGenerator.h"
#include <windows.h>
#include <cstdio>

static const wchar_t* kLatinPrefixes[] = { L"Settings", L"Config", L"Target",
                                           L"Apps", L"Modules", L"Data" };
static const wchar_t* kCyrPrefixes[] = { L"Настройки", L"Конфиг", L"Цель",
                                           L"Приложения", L"Модули", L"Данные" };

static void CreateChildren(HKEY parent, unsigned depth, unsigned maxDepth,
    unsigned seed, bool cyrillic, unsigned& count)
{
    if (depth >= maxDepth)
        return;

    unsigned branch = (depth < 2) ? 3 : 2;
    const wchar_t** prefixes = cyrillic ? kCyrPrefixes : kLatinPrefixes;

    for (unsigned i = 0; i < branch; ++i)
    {
        unsigned pick = (seed + i * 17 + depth * 31) % 6;
        wchar_t buf[64];
        swprintf_s(buf, L"%ls_%u_%u", prefixes[pick], depth + 1, i);

        HKEY child = nullptr;
        LSTATUS st = RegCreateKeyExW(parent, buf, 0, nullptr, REG_OPTION_NON_VOLATILE,
            KEY_READ | KEY_WRITE, nullptr, &child, nullptr);
        if (st != ERROR_SUCCESS)
            return;

        ++count;
        CreateChildren(child, depth + 1, maxDepth, seed * 11 + i + 1, cyrillic, count);
        RegCloseKey(child);
    }
}

bool GenerateTestTree(const std::wstring& runId, unsigned seed, bool cyrillic,
    std::wstring& outRootPath, unsigned& outCount)
{
    std::wstring subPath = L"Software\\OSiSP\\Lab06\\Student_008\\Run_" + runId;
    outRootPath = L"HKEY_CURRENT_USER\\" + subPath;

    HKEY root = nullptr;
    LSTATUS st = RegCreateKeyExW(HKEY_CURRENT_USER, subPath.c_str(), 0, nullptr,
        REG_OPTION_NON_VOLATILE, KEY_READ | KEY_WRITE, nullptr, &root, nullptr);
    if (st != ERROR_SUCCESS)
        return false;

    unsigned count = 0;
    CreateChildren(root, 0, 6, seed, cyrillic, count);
    RegCloseKey(root);

    outCount = count;
    return true;
}