#pragma once
#include <windows.h>
#include <string>

class RegKey
{
public:
    RegKey();
    ~RegKey();

    RegKey(const RegKey&) = delete;
    RegKey& operator=(const RegKey&) = delete;

    RegKey(RegKey&& other) noexcept;
    RegKey& operator=(RegKey&& other) noexcept;

    LSTATUS Open(HKEY parent, const std::wstring& sub, REGSAM sam = KEY_READ);
    HKEY get() const;
    operator HKEY() const;
    void Close();

private:
    HKEY key_;
};