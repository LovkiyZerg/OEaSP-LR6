#include "Logger.h"
#include "Utils.h"
#include <filesystem>
#include <cstdio>

Logger::Logger() : opened_(false), failed_(false) {}
Logger::~Logger() { Close(); }

bool Logger::Open(const std::wstring& path)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (opened_) return true;
    failed_ = false;
    std::error_code ec;
    std::filesystem::path p(path);
    if (p.has_parent_path())
        std::filesystem::create_directories(p.parent_path(), ec);
    file_.open(p, std::ios::out | std::ios::app | std::ios::binary);
    if (!file_.is_open())
    {
        std::fwprintf(stderr, L"[ERROR] Logger: cannot open log: %ls\n", path.c_str());
        return false;
    }
    opened_ = true;
    return true;
}

void Logger::Event(const std::wstring& type, const std::wstring& kv)
{
    std::lock_guard<std::mutex> lock(mutex_);
    std::wstring line = L"[" + NowTimestamp() + L"] " + type;
    if (!kv.empty()) line += L" " + kv;
    std::fwprintf(stdout, L"%ls\n", line.c_str());
    if (opened_ && !failed_)
    {
        std::string utf8 = ToUtf8(line);
        file_.write(utf8.data(), static_cast<std::streamsize>(utf8.size()));
        file_.put('\n');
        file_.flush();
        if (!file_) failed_ = true;
    }
}

void Logger::Close()
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (opened_)
    {
        file_.close();
        opened_ = false;
    }
}

bool Logger::Failed() const { return failed_; }