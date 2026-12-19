#pragma once
#include "BlockFile.h"
#include "IndexedFile.h"
#include "IndexedRecord.h"
#include <vector>
#include <string>

constexpr double ALFA = 0.75;

constexpr double REORG_LIMIT = 0.25;

constexpr int ALFA_LIMIT = (int)(RECORDS_PER_PAGE * ALFA);

class IndexedFile {
    string indexPath;
    string mainPath;
    string overflowPath;

    IOStats* stats;
    BlockFile indexFile;
    BlockFile mainFile;
    BlockFile overflowFile;

    int overflowCount = 0;

    int countMainPages();

public:
    IndexedFile(const string& idx, const string& mainF, const string& overF, IOStats* st);

    void readMainPage(int pageNo, vector<IndexedRecord>& records);
    void writeMainPage(int pageNo, const vector<IndexedRecord>& records);

    void readIndexPage(int pageNo, vector<IndexEntry>& entries);
    void writeIndexPage(int pageNo, const vector<IndexEntry>& entries);

    bool readOverflowRecord(int idx, IndexedRecord& record);
    void writeOverflowRecord(int idx, const IndexedRecord& record);

    IndexEntry readIndexEntry(int idx);
    void writeIndexEntry(int idx, const IndexEntry& entry);

    int indexSizeEntries();

    bool findIndexEntryForKey(int key, int& idxPos, IndexEntry& entry);

    void insertFirst(const IndexedRecord& record);
    void insertIntoOverflow(int& head, const IndexedRecord& record);
    void insertRecord(const IndexedRecord& record);

    bool shouldAutoReorganize();
    void reorganize();

    void printStructure();
    bool readRecordByKey(int key, IndexedRecord& out);
};


