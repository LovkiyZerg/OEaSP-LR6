#pragma once
#include <string>
#include <fstream>
#include <mutex>

class Logger
{
public:
    Logger();
    ~Logger();

    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;

    bool Open(const std::wstring& path);
    void Event(const std::wstring& type, const std::wstring& kv);
    void Close();
    bool Failed() const;

private:
    std::ofstream file_;
    std::mutex mutex_;
    bool opened_;
    bool failed_;
};