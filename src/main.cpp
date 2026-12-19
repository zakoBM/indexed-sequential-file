#include "IndexedFile.h"
#include "IndexedRecord.h"
#include <vector>
#include <string>
#include <iostream>
#include <sstream>
#include <random>

using namespace std;

bool executeCommand(const string& cmd, istream& in, IndexedFile& isam, IOStats& stats);

bool loadRecordsFromFile(const string& txtPath, IndexedFile& isam) {
    ifstream in(txtPath);
    if (!in) {
        cerr << "ERROR: nie mozna otworzyc pliku " << txtPath << "\n";
        return false;
    }

    cout << "Wczytywanie rekordow z pliku: " << txtPath << "\n";

    string line;
    int inserted = 0;

    while (getline(in, line)) {
        if (line.empty())
            continue;

        stringstream ss(line);

        IndexedRecord record;
        ss >> record.key >> record.stu.id;

        string name;
        ss >> name;

        if (!ss)
            continue;

        memset(record.stu.name, 0, NAME_LEN);
        strncpy_s(record.stu.name, NAME_LEN, name.c_str(), _TRUNCATE);

        for (int i = 0; i < YEARS; i++) {
            ss >> record.stu.avgYear[i];
        }

        if (!ss)
            continue;

        record.valid = true;
        record.overflowPointer = -1;

        isam.insertRecord(record);

        cout << "Wstawiono key=" << record.key << "\n";

        inserted++;
    }

    cout << "Lacznie wstawiono rekordow: " << inserted << "\n";
    return true;
}

void generateRecordsRandomKeys(int count, IndexedFile& isam) {
    std::mt19937 rng(42);

    std::uniform_int_distribution<int> keyDist(1, 10000);
    std::uniform_real_distribution<float> gradeDist(2.0f, 5.0f);

    for (int i = 0; i < count; i++) {
        IndexedRecord record;

        record.key = keyDist(rng);

        record.valid = true;
        record.overflowPointer = -1;

        record.stu.id = 1000 + i;
        string name = "S" + std::to_string(record.stu.id);
        memset(record.stu.name, 0, NAME_LEN);
        strncpy_s(record.stu.name, NAME_LEN, name.c_str(), _TRUNCATE);

        for (int y = 0; y < YEARS; y++)
            record.stu.avgYear[y] = gradeDist(rng);

        isam.insertRecord(record);
    }
}

void executeCommandsFromFile(const string& path, IndexedFile& isam, IOStats& stats) {
    ifstream in(path);
    if (!in) {
        cerr << "ERROR: nie mozna otworzyc pliku komend: " << path << "\n";
        return;
    }

    cout << "== Wykonywanie komend z pliku: " << path << " ==\n";

    string cmd;
    while (in >> cmd) {
        cout << "Komenda: " << cmd << "\n";
        if (!executeCommand(cmd, in, isam, stats))
            break;
    }
}

bool executeCommand(const string& command, istream& in, IndexedFile& isam, IOStats& stats) {
    IndexedRecord record;
    string name;
    int key;

    if (command == "EXIT") {
        cout << "koniec\n";
        return false;
    }
    else if (command == "INSERT") {
        in >> record.key;
        in >> record.stu.id;
        in >> name;

        memset(record.stu.name, 0, NAME_LEN);
        strncpy_s(record.stu.name, NAME_LEN, name.c_str(), _TRUNCATE);

        for (int i = 0; i < YEARS; ++i)
            in >> record.stu.avgYear[i];

        record.valid = true;
        record.overflowPointer = -1;

        isam.insertRecord(record);
        cout << "I/O: R=" << stats.pageReads << " W=" << stats.pageWrites << "\n";
    }
    else if (command == "FIND") {
        in >> key;
        if (isam.readRecordByKey(key, record)) {
            cout << "Znaleziono: key=" << record.key
                << " id=" << record.stu.id
                << " name=" << record.stu.name
                << "  oceny: ";
            for (int i = 0; i < YEARS; ++i) {
                cout << record.stu.avgYear[i];
                if (i < YEARS - 1) cout << ", ";
            }
            cout << "\n";
        }
        else {
            cout << "Brak rekordu o kluczu=" << key << "\n";
        }
        cout << "I/O: R=" << stats.pageReads << " W=" << stats.pageWrites << "\n";
    }
    else if (command == "PRINT") {
        isam.printStructure();
        cout << "I/O: R=" << stats.pageReads << " W=" << stats.pageWrites << "\n";
    }
    else if (command == "REORG") {
        isam.reorganize();
        cout << "I/O: R=" << stats.pageReads << " W=" << stats.pageWrites << "\n";
    }
    else if (command == "LOAD") {
        string file;
        in >> file;
        loadRecordsFromFile(file, isam);
        cout << "I/O: R=" << stats.pageReads << " W=" << stats.pageWrites << "\n";
    }
    else if (command == "BATCH") {
        string file;
        in >> file;
        executeCommandsFromFile(file, isam, stats);
    }
    else if (command == "GENRANDOM") {
        int n;
        in >> n;
        generateRecordsRandomKeys(n, isam);
        cout << "I/O: R=" << stats.pageReads << " W=" << stats.pageWrites << "\n";
    }
    else if (command == "GENRANDOM") {
        int n;
        in >> n;
        generateRecordsRandomKeys(n, isam);
        cout << "I/O: R=" << stats.pageReads << " W=" << stats.pageWrites << "\n";
    }
    else {
        cout << "Nieznana komenda: " << command << "\n";
    }

    stats.pageReads = stats.pageWrites = 0;
    return true;
}

int main() {
    IOStats stats;
    IndexedFile isam("index.bin", "data_main.bin", "data_overflow.bin", &stats);

    while (true) {
        cout << "\nDostepne komendy:\n";
        cout << "INSERT key id name oceny\n";
        cout << "FIND key\n";
        cout << "PRINT\n";
        cout << "REORG\n";
        cout << "LOAD plik\n";
        cout << "BATCH plik\n";
        cout << "GENRANDOM \n";
        cout << "EXIT\n> ";

        string command;
        cin >> command;
        if (!executeCommand(command, cin, isam, stats))
            break;
    }

    return 0;
}
