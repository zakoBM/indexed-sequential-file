#include "BlockFile.h"
#include <cstring>
#include <iostream>

using namespace std;

BlockFile::BlockFile(const string& path, bool truncate, int record_bytes, IOStats* stats)
    : stats(stats)
{
    page_bytes = record_bytes * RECORDS_PER_PAGE;

    if (truncate) {
        ofstream make_empty(path, ios::binary | ios::trunc);
    }

    file.open(path, ios::binary | ios::in | ios::out);
    if (!file) {
        ofstream create(path, ios::binary);
        file.open(path, ios::binary | ios::in | ios::out);
    }
    if (!file)
        cerr << "ERROR: open failed\n";
}

void BlockFile::readPage(int pageIdx, char* buffer) {
    file.seekg(static_cast<streamoff>(pageIdx * page_bytes), ios::beg);
    file.read(buffer, page_bytes);
    streamsize got = file.gcount();

    if (got != static_cast<streamsize>(page_bytes)) {
        if (got > 0)
            memset(buffer + got, 0, page_bytes - static_cast<int>(got));
        else
            memset(buffer, 0, page_bytes);
        file.clear();
    }

    if (stats)
        stats->pageReads++;
}

void BlockFile::writePage(int pageIdx, const char* buffer) {
    file.seekp(static_cast<streamoff>(pageIdx * page_bytes), ios::beg);
    file.write(buffer, page_bytes);

    file.flush();

    if (!file)
        cerr << "ERROR: writePage failed\n";

    if (stats)
        stats->pageWrites++;
}

void BlockFile::flush() {
    file.flush();
}

void BlockFile::close() {
    if (file.is_open())
        file.close();
}

int BlockFile::get_page_bytes() {
    return page_bytes;
}

int BlockFile::get_records_per_page() {
    return records_per_page;
}
