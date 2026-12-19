#pragma once
#include <cstring>
#include <string>

constexpr int YEARS = 5;
constexpr int NAME_LEN = 32;
constexpr int RECORD_BYTES = sizeof(int) + NAME_LEN * sizeof(char) + YEARS * sizeof(float);

struct Student {
    int   id;
    char  name[NAME_LEN];
    float avgYear[YEARS];

    void serialize(char* out) const {
        int off = 0;
        memcpy(out + off, &id, sizeof(int));
        off += sizeof(int);
        memcpy(out + off, name, NAME_LEN);
        off += NAME_LEN;
        memcpy(out + off, avgYear, YEARS * sizeof(float));
        off += YEARS * sizeof(float);
    }

    void deserialize(const char* in) {
        int off = 0;
        memcpy(&id, in + off, sizeof(int));
        off += sizeof(int);
        memcpy(name, in + off, NAME_LEN);
        off += NAME_LEN;
        memcpy(avgYear, in + off, YEARS * sizeof(float));
        off += YEARS * sizeof(float);
    }
};
