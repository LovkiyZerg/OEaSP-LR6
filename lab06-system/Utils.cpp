#include "Utils.h"
#include <cstdio>
#include <cstdlib>
#include <cwctype>

std::wstring LastErrorText(DWORD code)
{
    LPWSTR buffer = nullptr;
    DWORD len = FormatMessageW(
        FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
        nullptr, code, MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
        reinterpret_cast<LPWSTR>(&buffer), 0, nullptr);

    std::wstring result;
    if (len != 0 && buffer != nullptr)
    {
        result.assign(buffer, len);
        while (!result.empty() &&
            (result.back() == L'\r' || result.back() == L'\n' || result.back() == L' '))
            result.pop_back();
    }
    if (buffer != nullptr)
        LocalFree(buffer);

    if (result.empty())
    {
        wchar_t fallback[64];
        swprintf_s(fallback, L"Unknown error %lu", static_cast<unsigned long>(code));
        result = fallback;
    }
    return result;
}

void PrintWin32Error(const wchar_t* func, const wchar_t* op, DWORD code)
{
    std::fwprintf(stderr, L"[ERROR] %ls: %ls failed, code=%lu (%ls)\n",
        op, func, static_cast<unsigned long>(code), LastErrorText(code).c_str());
}

void PrintRegError(const wchar_t* func, const wchar_t* op, LSTATUS st)
{
    std::fwprintf(stderr, L"[ERROR] %ls: %ls failed, status=%ld (%ls)\n",
        op, func, static_cast<long>(st), LastErrorText(static_cast<DWORD>(st)).c_str());
}

bool ContainsNoCase(const std::wstring& hay, const std::wstring& needle)
{
    if (needle.empty())
        return true;
    if (hay.size() < needle.size())
        return false;

    std::wstring h = hay;
    std::wstring n = needle;
    CharLowerBuffW(&h[0], static_cast<DWORD>(h.size()));
    CharLowerBuffW(&n[0], static_cast<DWORD>(n.size()));
    return h.find(n) != std::wstring::npos;
}

bool ParseUInt(const std::wstring& s, unsigned& out)
{
    if (s.empty())
        return false;
    wchar_t* end = nullptr;
    unsigned long v = std::wcstoul(s.c_str(), &end, 10);
    if (end == s.c_str() || *end != L'\0')
        return false;
    out = static_cast<unsigned>(v);
    return true;
}

std::wstring NowTimestamp()
{
    SYSTEMTIME st;
    GetLocalTime(&st);
    wchar_t buf[32];
    swprintf_s(buf, L"%02u:%02u:%02u.%03u",
        st.wHour, st.wMinute, st.wSecond, st.wMilliseconds);
    return buf;
}

std::string ToUtf8(const std::wstring& s)
{
    if (s.empty())
        return std::string();
    int len = WideCharToMultiByte(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()),
        nullptr, 0, nullptr, nullptr);
    std::string out(static_cast<size_t>(len), '\0');
    WideCharToMultiByte(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()),
        out.data(), len, nullptr, nullptr);
    return out;
}

bool IsBlank(const std::wstring& s)
{
    for (wchar_t c : s)
        if (!std::iswspace(c))
            return false;
    return true;
}