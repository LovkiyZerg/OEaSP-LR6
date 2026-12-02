#pragma once
#include <windows.h>
#include <string>

void PrintWin32Error(const wchar_t* func, const wchar_t* op, DWORD code);
void PrintRegError(const wchar_t* func, const wchar_t* op, LSTATUS st);
std::wstring LastErrorText(DWORD code);
bool ContainsNoCase(const std::wstring& hay, const std::wstring& needle);
bool ParseUInt(const std::wstring& s, unsigned& out);
bool IsBlank(const std::wstring& s);
std::wstring NowTimestamp();
std::string ToUtf8(const std::wstring& s);