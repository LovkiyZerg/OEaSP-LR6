#pragma once
#include <string>

bool GenerateTestTree(const std::wstring& runId, unsigned seed, bool cyrillic,
    std::wstring& outRootPath, unsigned& outCount);