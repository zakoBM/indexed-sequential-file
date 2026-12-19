#include "BlockFile.h"
#include "IndexedFile.h"
#include "IndexedRecord.h"
#include <algorithm>
#include <iostream>

using namespace std;

IndexedFile::IndexedFile(const string& indexF, const string& mainF, const string& overF, IOStats* st)
    : indexPath(indexF),
    mainPath(mainF),
    overflowPath(overF),
    stats(st),
    indexFile(indexF, true, INDEX_ENTRY_BYTES, st),
    mainFile(mainF, true, INDEXED_RECORD_BYTES, st),
    overflowFile(overF, true, INDEXED_RECORD_BYTES, st) {}

void IndexedFile::readMainPage(int pageNo, vector<IndexedRecord>& records) {
    vector<char> buffer(mainFile.get_page_bytes());

    mainFile.readPage(pageNo, buffer.data());
    records.resize(RECORDS_PER_PAGE);

    for (int i = 0; i < RECORDS_PER_PAGE; i++) {
        records[i].deserialize(buffer.data() + i * INDEXED_RECORD_BYTES);
    }
}

void IndexedFile::writeMainPage(int pageNo, const vector<IndexedRecord>& records) {
    vector<char> buffer(mainFile.get_page_bytes());

    for (int i = 0; i < RECORDS_PER_PAGE; i++) {
        records[i].serialize(buffer.data() + i * INDEXED_RECORD_BYTES);
    }

    mainFile.writePage(pageNo, buffer.data());
}

void IndexedFile::readIndexPage(int pageNo, vector<IndexEntry>& entries) {
    vector<char> buffer(indexFile.get_page_bytes());

    indexFile.readPage(pageNo, buffer.data());
    entries.resize(RECORDS_PER_PAGE);

    for (int i = 0; i < RECORDS_PER_PAGE; i++) {
        entries[i].deserialize(buffer.data() + i * INDEX_ENTRY_BYTES);
    }
}

void IndexedFile::writeIndexPage(int pageNo, const vector<IndexEntry>& entries) {
    vector<char> buffer(indexFile.get_page_bytes());

    for (int i = 0; i < RECORDS_PER_PAGE; i++) {
        entries[i].serialize(buffer.data() + i * INDEX_ENTRY_BYTES);
    }

    indexFile.writePage(pageNo, buffer.data());
}

bool IndexedFile::readOverflowRecord(int idx, IndexedRecord& record) {
    int pageNo = idx / RECORDS_PER_PAGE;
    int offset = idx % RECORDS_PER_PAGE;

    vector<char> buffer(overflowFile.get_page_bytes());

    overflowFile.readPage(pageNo, buffer.data());
    record.deserialize(buffer.data() + offset * INDEXED_RECORD_BYTES);

    return record.valid;
}

void IndexedFile::writeOverflowRecord(int idx, const IndexedRecord& record) {
    int pageNo = idx / RECORDS_PER_PAGE;
    int offset = idx % RECORDS_PER_PAGE;

    vector<char> buffer(overflowFile.get_page_bytes());

    overflowFile.readPage(pageNo, buffer.data());
    record.serialize(buffer.data() + offset * INDEXED_RECORD_BYTES);

    overflowFile.writePage(pageNo, buffer.data());
}

IndexEntry IndexedFile::readIndexEntry(int idx) {
    int pageNo = idx / RECORDS_PER_PAGE;
    int offset = idx % RECORDS_PER_PAGE;

    vector<IndexEntry> entries;
    readIndexPage(pageNo, entries);

    return entries[offset];
}

void IndexedFile::writeIndexEntry(int idx, const IndexEntry& entry) {
    int pageNo = idx / RECORDS_PER_PAGE;
    int offset = idx % RECORDS_PER_PAGE;

    vector<IndexEntry> entries;
    readIndexPage(pageNo, entries);

    entries[offset] = entry;
    writeIndexPage(pageNo, entries);
}



int IndexedFile::indexSizeEntries() {
    ifstream file(indexPath, ios::binary | ios::ate);
    if (!file)
        return 0;

    int bytes = static_cast<int>(file.tellg());
    if (bytes <= 0)
        return 0;
    return bytes / INDEX_ENTRY_BYTES;
}

bool IndexedFile::findIndexEntryForKey(int key, int& idxPos, IndexEntry& entry) {
    int indexSize = indexSizeEntries();
    if (indexSize == 0)
        return false;

    int lowest = 0;
    int highest = indexSize - 1;
    int best = -1;

    int cachedPageNo = -1;
    vector<IndexEntry> cachedEntries;

    while (lowest <= highest) {
        int mid = (lowest + highest) / 2;

        int pageNo = mid / RECORDS_PER_PAGE;
        int offset = mid % RECORDS_PER_PAGE;

        if (pageNo != cachedPageNo) {
            readIndexPage(pageNo, cachedEntries);
            cachedPageNo = pageNo;
        }

        IndexEntry e = cachedEntries[offset];

        if (e.firstKey <= key) {
            best = mid;
            lowest = mid + 1;
        }
        else {
            highest = mid - 1;
        }
    }

    if (best == -1)
        return false;

    int pageNo = best / RECORDS_PER_PAGE;
    int offset = best % RECORDS_PER_PAGE;

    if (pageNo != cachedPageNo) {
        readIndexPage(pageNo, cachedEntries);
        cachedPageNo = pageNo;
    }

    idxPos = best;
    entry = cachedEntries[offset];
    return true;
}

void IndexedFile::insertFirst(const IndexedRecord& record) {
    vector<IndexedRecord> page(RECORDS_PER_PAGE);
    for (int i = 0; i < page.size(); i++) {
        page[i].valid = false;
    }
    page[0] = record;
    page[0].valid = true;
    writeMainPage(0, page);

    vector<IndexEntry> entries(RECORDS_PER_PAGE);
    for (int i = 0; i < entries.size(); i++) {
        entries[i].firstKey = INT_MAX;
        entries[i].pageNo = -1;
    }
    entries[0].firstKey = record.key;
    entries[0].pageNo = 0;
    writeIndexPage(0, entries);
}

void IndexedFile::insertIntoOverflow(int& head, const IndexedRecord& record) {
    IndexedRecord node = record;
    node.valid = true;
    node.overflowPointer = -1;

    int newIdx = overflowCount++;

    if (head == -1) {
        writeOverflowRecord(newIdx, node);
        head = newIdx;
        return;
    }

    int currentIdx = head;
    IndexedRecord current;
    readOverflowRecord(currentIdx, current);

    if (node.key < current.key) {
        node.overflowPointer = head;
        writeOverflowRecord(newIdx, node);
        head = newIdx;
        return;
    }

    while (true) {
        int nextIdx = current.overflowPointer;

        if (nextIdx == -1) {
            current.overflowPointer = newIdx;
            writeOverflowRecord(currentIdx, current);
            writeOverflowRecord(newIdx, node);
            return;
        }

        IndexedRecord next;
        readOverflowRecord(nextIdx, next);

        if (node.key < next.key) {
            node.overflowPointer = nextIdx;
            writeOverflowRecord(newIdx, node);

            current.overflowPointer = newIdx;
            writeOverflowRecord(currentIdx, current);
            return;
        }
        currentIdx = nextIdx;
        current = next;
    }
}

void IndexedFile::insertRecord(const IndexedRecord& record) {
    int idxPos;
    IndexEntry entry;

    int indexSize = indexSizeEntries();
    if (indexSize == 0) {
        insertFirst(record);
        return;
    }

    if (!findIndexEntryForKey(record.key, idxPos, entry)) {
        idxPos = 0;
        entry = readIndexEntry(0);
    }

    vector<IndexedRecord> page;
    readMainPage(entry.pageNo, page);

    int used = 0;
    for (int i = 0; i < RECORDS_PER_PAGE; i++)
        if (page[i].valid)
            used++;

    if (used < RECORDS_PER_PAGE) {
        vector<IndexedRecord> temp;
        for (int i = 0; i < RECORDS_PER_PAGE; i++)
            if (page[i].valid)
                temp.push_back(page[i]);
        temp.push_back(record);

        sort(temp.begin(), temp.end(), [](const IndexedRecord& a, const IndexedRecord& b) {return a.key < b.key;});

        for (int i = 0; i < RECORDS_PER_PAGE; i++) {
            page[i].valid = false;
            page[i].overflowPointer = -1;
        }

        for (int i = 0; i < (int)temp.size() && i < RECORDS_PER_PAGE; i++) {
            page[i] = temp[i];
            page[i].valid = true;
            page[i].overflowPointer = -1;
        }
        writeMainPage(entry.pageNo, page);

        IndexEntry e = entry;
        e.firstKey = page[0].key;
        writeIndexEntry(idxPos, e);
    }
    else {
        int minSlot = 0;

        if (record.key < page[minSlot].key) {
            IndexedRecord displaced = page[minSlot];

            page[minSlot] = record;
            page[minSlot].valid = true;

            int head = page[minSlot].overflowPointer;
            insertIntoOverflow(head, displaced);
            page[minSlot].overflowPointer = head;

            writeMainPage(entry.pageNo, page);

            IndexEntry e = entry;
            e.firstKey = page[0].key;
            writeIndexEntry(idxPos, e);

        }
        else {
            int anchor = 0;
            for (int i = 0; i < RECORDS_PER_PAGE; i++) {
                if (page[i].valid && page[i].key <= record.key)
                    anchor = i;
            }

            int head = page[anchor].overflowPointer;
            insertIntoOverflow(head, record);
            page[anchor].overflowPointer = head;

            writeMainPage(entry.pageNo, page);
        }
    }

    if (shouldAutoReorganize()) {
        cout << "== AUTOMATYCZNA REORGANIZACJA ==\n";
        reorganize();
    }
}

int IndexedFile::countMainPages() {
    int mainPages = 0;
    ifstream mainfile(mainPath, ios::binary | ios::ate);
    if (mainfile) {
        int bytes = static_cast<int>(mainfile.tellg());
        mainPages = bytes / mainFile.get_page_bytes();
    }
    return mainPages;
}

bool IndexedFile::shouldAutoReorganize() {
    int mainPages = countMainPages();

    if (mainPages <= 0)
        return false;

    int mainCapacitySlots = mainPages * RECORDS_PER_PAGE;

    int overflow_limit = mainCapacitySlots * REORG_LIMIT;
    if (overflowCount >= overflow_limit)
        return true;

    return false;
}

void IndexedFile::reorganize() {
    cout << "== REORGANIZACJA START ==\n";

    string newMainPath = "new_" + mainPath;
    string newIndexPath = "new_" + indexPath;
    string newOverflowPath = "new_" + overflowPath;
    BlockFile newMain(newMainPath, true, INDEXED_RECORD_BYTES, stats);
    BlockFile newIndex(newIndexPath, true, INDEX_ENTRY_BYTES, stats);
    BlockFile newOverflow(newOverflowPath, true, INDEXED_RECORD_BYTES, stats);

    int mainPages = countMainPages();

    vector<IndexedRecord> outPage(RECORDS_PER_PAGE);
    for (int i = 0; i < RECORDS_PER_PAGE; i++) {
        outPage[i].valid = false;
        outPage[i].overflowPointer = -1;
    }

    vector<IndexEntry> idxPage(RECORDS_PER_PAGE);
    for (int i = 0; i < RECORDS_PER_PAGE; i++) {
        idxPage[i].firstKey = INT_MAX;
        idxPage[i].pageNo = -1;
    }

    int outPageNo = 0;
    int outCount = 0;
    int idxPageNo = 0;
    int idxEntryCount = 0;

    for (int p = 0; p < mainPages; p++) {
        vector<IndexedRecord> page;
        readMainPage(p, page);

        for (int i = 0; i < RECORDS_PER_PAGE; i++) {
            if (!page[i].valid)
                continue;

            outPage[outCount] = page[i];
            outPage[outCount].valid = true;
            outPage[outCount].overflowPointer = -1;
            outCount++;

            if (outCount == ALFA_LIMIT) {
                vector<char> buffer(newMain.get_page_bytes());
                for (int k = 0; k < RECORDS_PER_PAGE; k++)
                    outPage[k].serialize(buffer.data() + k * INDEXED_RECORD_BYTES);
                newMain.writePage(outPageNo, buffer.data());

                idxPage[idxEntryCount].firstKey = outPage[0].key;
                idxPage[idxEntryCount].pageNo = outPageNo;
                idxEntryCount++;

                if (idxEntryCount == RECORDS_PER_PAGE) {
                    vector<char> indexbuffer(newIndex.get_page_bytes());
                    for (int k = 0; k < RECORDS_PER_PAGE; k++)
                        idxPage[k].serialize(indexbuffer.data() + k * INDEX_ENTRY_BYTES);
                    newIndex.writePage(idxPageNo++, indexbuffer.data());

                    idxEntryCount = 0;
                    for (int k = 0; k < RECORDS_PER_PAGE; k++) {
                        idxPage[k].firstKey = INT_MAX;
                        idxPage[k].pageNo = -1;
                    }
                }

                outPageNo++;
                outCount = 0;
                for (int k = 0; k < RECORDS_PER_PAGE; k++) {
                    outPage[k].valid = false;
                    outPage[k].overflowPointer = -1;
                }
            }

            int current = page[i].overflowPointer;
            while (current != -1) {
                IndexedRecord over;
                if (!readOverflowRecord(current, over))
                    break;

                outPage[outCount] = over;
                outPage[outCount].valid = true;
                outPage[outCount].overflowPointer = -1;
                outCount++;

                if (outCount == ALFA_LIMIT) {
                    vector<char> buf(newMain.get_page_bytes());
                    for (int k = 0; k < RECORDS_PER_PAGE; k++)
                        outPage[k].serialize(buf.data() + k * INDEXED_RECORD_BYTES);
                    newMain.writePage(outPageNo, buf.data());

                    idxPage[idxEntryCount].firstKey = outPage[0].key;
                    idxPage[idxEntryCount].pageNo = outPageNo;
                    idxEntryCount++;

                    if (idxEntryCount == RECORDS_PER_PAGE) {
                        vector<char> ibuf(newIndex.get_page_bytes());
                        for (int k = 0; k < RECORDS_PER_PAGE; k++)
                            idxPage[k].serialize(ibuf.data() + k * INDEX_ENTRY_BYTES);
                        newIndex.writePage(idxPageNo++, ibuf.data());

                        idxEntryCount = 0;
                        for (int k = 0; k < RECORDS_PER_PAGE; k++) {
                            idxPage[k].firstKey = INT_MAX;
                            idxPage[k].pageNo = -1;
                        }
                    }

                    outPageNo++;
                    outCount = 0;
                    for (int k = 0; k < RECORDS_PER_PAGE; k++) {
                        outPage[k].valid = false;
                        outPage[k].overflowPointer = -1;
                    }
                }

                current = over.overflowPointer;
            }
        }
    }

    if (outCount > 0) {
        vector<char> buffer(newMain.get_page_bytes());
        for (int k = 0; k < RECORDS_PER_PAGE; k++)
            outPage[k].serialize(buffer.data() + k * INDEXED_RECORD_BYTES);
        newMain.writePage(outPageNo, buffer.data());

        idxPage[idxEntryCount].firstKey = outPage[0].key;
        idxPage[idxEntryCount].pageNo = outPageNo;
        idxEntryCount++;
    }

    if (idxEntryCount > 0) {
        vector<char> indexbuffer(newIndex.get_page_bytes());
        for (int k = 0; k < RECORDS_PER_PAGE; k++)
            idxPage[k].serialize(indexbuffer.data() + k * INDEX_ENTRY_BYTES);
        newIndex.writePage(idxPageNo, indexbuffer.data());
    }

    newMain.close();
    newIndex.close();
    newOverflow.close();

    mainFile.close();
    indexFile.close();
    overflowFile.close();

    remove(mainPath.c_str());
    remove(indexPath.c_str());
    remove(overflowPath.c_str());

    rename(newMainPath.c_str(), mainPath.c_str());
    rename(newIndexPath.c_str(), indexPath.c_str());
    rename(newOverflowPath.c_str(), overflowPath.c_str());

    mainFile = BlockFile(mainPath, false, INDEXED_RECORD_BYTES, stats);
    indexFile = BlockFile(indexPath, false, INDEX_ENTRY_BYTES, stats);
    overflowFile = BlockFile(overflowPath, false, INDEXED_RECORD_BYTES, stats);
    overflowCount = 0;

    cout << "== REORGANIZACJA KONIEC ==\n";
}



void IndexedFile::printStructure() {
    cout << "\n=== INDEKS ===\n";
    int nIdx = indexSizeEntries();
    int idxPages = (nIdx + RECORDS_PER_PAGE - 1) / RECORDS_PER_PAGE;

    for (int p = 0; p < idxPages; p++) {
        vector<IndexEntry> entries;
        readIndexPage(p, entries);
        for (int i = 0; i < RECORDS_PER_PAGE; i++) {
            int global = p * RECORDS_PER_PAGE + i;
            if (global >= nIdx) 
                break;
            if (entries[i].pageNo >= 0) {
                cout << "Idx " << global << ": firstKey=" << entries[i].firstKey
                    << " pageNo=" << entries[i].pageNo << "\n";
            }
        }
    }

    cout << "\n=== CZESC GLOWNA ===\n";
    ifstream mainfile(mainPath, ios::binary | ios::ate);
    int mainbytes = 0;
    if (mainfile) {
        mainbytes = static_cast<int>(mainfile.tellg());
    }
    int mainpages = mainbytes / mainFile.get_page_bytes();
    for (int p = 0; p < mainpages; p++) {
        vector<IndexedRecord> page;
        readMainPage(p, page);
        cout << "Strona " << p << ":\n";
        for (int i = 0; i < RECORDS_PER_PAGE; i++) {
            if (page[i].valid)
                cout << "  slot " << i << " key=" << page[i].key
                << " id=" << page[i].stu.id
                << " name=" << string(page[i].stu.name, strnlen(page[i].stu.name, NAME_LEN))
                << " overflow=" << page[i].overflowPointer << "\n";
            else
                cout << "  slot " << i << " [PUSTY]\n";
        }
    }

    cout << "\n=== OVERFLOW ===\n";
    ifstream overfile(overflowPath, ios::binary | ios::ate);
    int overbytes = 0;
    if (overfile) {
        overbytes = static_cast<int>(overfile.tellg());
    }
    int overpages = overbytes / overflowFile.get_page_bytes();
    for (int p = 0; p < overpages; p++) {
        vector<char> buffer(overflowFile.get_page_bytes());
        overflowFile.readPage(p, buffer.data());
        cout << "Strona OVF " << p << ":\n";
        for (int i = 0; i < RECORDS_PER_PAGE; i++) {
            IndexedRecord record;
            record.deserialize(buffer.data() + i * INDEXED_RECORD_BYTES);
            if (record.valid)
                cout << "  slot " << i << " [idx=" << (p * RECORDS_PER_PAGE + i)
                << "] key=" << record.key
                << " id=" << record.stu.id
                << " name=" << string(record.stu.name, strnlen(record.stu.name, NAME_LEN))
                << " next=" << record.overflowPointer << "\n";
            else
                cout << "  slot " << i << " [PUSTY]\n";
        }
    }
}

bool IndexedFile::readRecordByKey(int key, IndexedRecord& out) {

    int idxPos = -1;
    IndexEntry entry;

    int indexSize = indexSizeEntries();
    if (indexSize == 0) 
        return false;

    if (!findIndexEntryForKey(key, idxPos, entry)) {
        idxPos = 0;
        entry = readIndexEntry(0);
    }

    vector<IndexedRecord> page;
    readMainPage(entry.pageNo, page);

    for (int i = 0; i < RECORDS_PER_PAGE; i++) {
        if (page[i].valid && page[i].key == key) {
            out = page[i];
            return true;
        }
    }

    int anchor = 0;
    for (int i = 0; i < RECORDS_PER_PAGE; i++) {
        if (page[i].valid && page[i].key <= key)
            anchor = i;
    }

    int current = page[anchor].overflowPointer;

    int steps = 0;
    const int MAX_STEPS = overflowCount + 5;

    while (current != -1 && steps < MAX_STEPS) {
        IndexedRecord over;
        if (!readOverflowRecord(current, over))
            break;

        if (over.key == key) {
            out = over;
            return true;
        }

        if (over.key > key) 
            break;

        current = over.overflowPointer;
        steps++;
    }

    return false;
}