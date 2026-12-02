#include "CsvWriter.h"
#include "Utils.h"
#include <filesystem>

CsvWriter::CsvWriter() : opened_(false), failed_(false) {}

CsvWriter::~CsvWriter() { Close(); }

bool CsvWriter::Open(const std::wstring& path)
{
    if (opened_)
        return true;
    failed_ = false;
    std::error_code ec;
    std::filesystem::path p(path);
    if (p.has_parent_path())
        std::filesystem::create_directories(p.parent_path(), ec);
    file_.open(p, std::ios::out | std::ios::trunc | std::ios::binary);
    if (!file_.is_open())
        return false;
    opened_ = true;
    const unsigned char bom[] = { 0xEF, 0xBB, 0xBF };
    file_.write(reinterpret_cast<const char*>(bom), 3);
    if (!file_) { failed_ = true; return false; }
    return true;
}

std::wstring CsvWriter::Escape(const std::wstring& s)
{
    bool needQuote = false;
    for (wchar_t c : s)
    {
        if (c == L'"' || c == L',' || c == L'\n' || c == L'\r')
        {
            needQuote = true;
            break;
        }
    }
    if (!needQuote)
        return s;

    std::wstring out;
    out.reserve(s.size() + 2);
    out.push_back(L'"');
    for (wchar_t c : s)
    {
        if (c == L'"')
            out.push_back(L'"');
        out.push_back(c);
    }
    out.push_back(L'"');
    return out;
}

void CsvWriter::WriteRow(std::initializer_list<std::wstring> vals)
{
    if (!opened_ || failed_)
        return;
    std::wstring line;
    bool first = true;
    for (const auto& v : vals)
    {
        if (!first) line += L",";
        line += Escape(v);
        first = false;
    }
    std::string utf8 = ToUtf8(line);
    file_.write(utf8.data(), static_cast<std::streamsize>(utf8.size()));
    file_.put('\n');
    if (!file_)
        failed_ = true;
}

void CsvWriter::Close()
{
    if (opened_)
    {
        file_.close();
        opened_ = false;
    }
}

bool CsvWriter::Failed() const { return failed_; }