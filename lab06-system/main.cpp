#include <windows.h>
#include <cstdio>
#include "Utils.h"

int wmain(int argc, wchar_t** argv)
{
    (void)argc;
    (void)argv;

    std::wprintf(L"OK\n");

    PrintWin32Error(L"FormatMessageW", L"test", ERROR_FILE_NOT_FOUND);

    if (ContainsNoCase(L"Target_Sub_12", L"target"))
        std::wprintf(L"ContainsNoCase: hit\n");
    else
        std::wprintf(L"ContainsNoCase: miss\n");

    std::wprintf(L"NowTimestamp: %ls\n", NowTimestamp().c_str());

    return 0;
}