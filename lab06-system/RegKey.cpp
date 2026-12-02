#include "RegKey.h"
#include <utility>

RegKey::RegKey() : key_(nullptr) {}

RegKey::~RegKey()
{
    Close();
}

RegKey::RegKey(RegKey&& other) noexcept : key_(other.key_)
{
    other.key_ = nullptr;
}

RegKey& RegKey::operator=(RegKey&& other) noexcept
{
    if (this != &other)
    {
        Close();
        key_ = other.key_;
        other.key_ = nullptr;
    }
    return *this;
}

LSTATUS RegKey::Open(HKEY parent, const std::wstring& sub, REGSAM sam)
{
    Close();
    return RegOpenKeyExW(parent, sub.c_str(), 0, sam, &key_);
}

HKEY RegKey::get() const
{
    return key_;
}

RegKey::operator HKEY() const
{
    return key_;
}

void RegKey::Close()
{
    if (key_ != nullptr)
    {
        RegCloseKey(key_);
        key_ = nullptr;
    }
}