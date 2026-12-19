#pragma once
#include <fstream>
#include <string>

struct IOStats {
    int pageReads = 0;
    int pageWrites = 0;
};

constexpr int RECORDS_PER_PAGE = 8;

class BlockFile {
private:
    std::fstream file;
    IOStats* stats;
    int page_bytes;
    int records_per_page = 8;

public:
    BlockFile(const std::string& path, bool truncate, int record_bytes, IOStats* stats);

    void readPage(int pageIdx, char* buffer);
    void writePage(int pageIdx, const char* buffer);
    void flush();
    void close();

    int get_page_bytes();
    int get_records_per_page();
};
