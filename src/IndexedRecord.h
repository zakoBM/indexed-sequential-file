#pragma once
#include "Student.h"

using namespace std;

constexpr int INDEXED_RECORD_BYTES = sizeof(int) + RECORD_BYTES + sizeof(int) + sizeof(bool);

struct IndexedRecord {
    int key = INT_MAX;
    Student stu;
    int overflowPointer = -1;
    bool valid = false;

    void serialize(char* out) const {
        int off = 0;
        memcpy(out + off, &key, sizeof(key)); 
        off += sizeof(key);
        stu.serialize(out + off);             
        off += sizeof(int) + NAME_LEN * sizeof(char) + YEARS * sizeof(float);
        memcpy(out + off, &overflowPointer, sizeof(overflowPointer));
        off += sizeof(overflowPointer);
        memcpy(out + off, &valid, sizeof(valid));               
        off += sizeof(valid);
    }

    void deserialize(const char* in) {
        int off = 0;
        memcpy(&key, in + off, sizeof(key)); 
        off += sizeof(key);
        stu.deserialize(in + off);           
        off += sizeof(int) + NAME_LEN * sizeof(char) + YEARS * sizeof(float);
        memcpy(&overflowPointer, in + off, sizeof(overflowPointer));
        off += sizeof(overflowPointer);
        memcpy(&valid, in + off, sizeof(valid));               
        off += sizeof(valid);
    }
};

constexpr int INDEX_ENTRY_BYTES = sizeof(int) + sizeof(int) + sizeof(int);

struct IndexEntry {
    int firstKey;
    int pageNo;

    void serialize(char* out) const {
        int off = 0;
        memcpy(out + off, &firstKey, sizeof(firstKey)); 
        off += sizeof(firstKey);
        memcpy(out + off, &pageNo, sizeof(pageNo));     
        off += sizeof(pageNo);
    }

    void deserialize(const char* in) {
        int off = 0;
        memcpy(&firstKey, in + off, sizeof(firstKey)); 
        off += sizeof(firstKey);
        memcpy(&pageNo, in + off, sizeof(pageNo));     
        off += sizeof(pageNo);
    }
};
