#pragma once
#include <string>
#include <fstream>
#include <initializer_list>

class CsvWriter
{
public:
    CsvWriter();
    ~CsvWriter();

    CsvWriter(const CsvWriter&) = delete;
    CsvWriter& operator=(const CsvWriter&) = delete;

    bool Open(const std::wstring& path);
    void WriteRow(std::initializer_list<std::wstring> vals);
    void Close();
    bool Failed() const;

private:
    std::ofstream file_;
    bool opened_;
    bool failed_;
    static std::wstring Escape(const std::wstring& s);
};