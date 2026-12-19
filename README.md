# Indexed Sequential File (ISAM)

C++ implementation of indexed-sequential file organization (ISAM) with a binary index, main data pages and linked overflow records. The project explores how storage configuration affects block I/O costs for insertion, search and file reorganization.

Developed as a university Database Structures coursework project in 2025.

## Features

- Key-based record insertion and search through a sparse page index.
- Sorted main data pages and linked overflow chains.
- Automatic and manual file reorganization.
- Simulated block reads and writes with operation-level I/O counters.
- Text file imports, seeded random record generation and batch commands.
- Inspection of index, main area and overflow area from the console.

## Build and run

The project uses the C++ standard library and runs on Windows. The interactive console messages are in Polish.

### Visual Studio 2022

Open [SBD_proj2.sln](SBD_proj2.sln) with the Desktop development with C++ workload and build the Release / x64 configuration. From the repository directory, use the following command.

```powershell
.\x64\Release\SBD_proj2.exe
```

### MinGW-w64 / GCC

With `g++` available on PATH, run the following commands in PowerShell from the repository directory.

```powershell
New-Item -ItemType Directory -Force build
g++ -std=c++17 src/main.cpp src/BlockFile.cpp src/IndexedFile.cpp -o build/indexed-sequential-file.exe
.\build\indexed-sequential-file.exe
```

## Usage

Enter the following commands at the program prompt.

```text
BATCH examples/commands.txt
EXIT
```

The demo loads eight fictitious records, inserts two more, searches for records and displays the structures before and after automatic and manual reorganization. `FIND 999` demonstrates a missing key.

| Command | Action |
| --- | --- |
| `INSERT <key> <id> <name> <g1> <g2> <g3> <g4> <g5>` | Insert a student record |
| `FIND <key>` | Search for a record by key |
| `PRINT` | Display index, main pages and overflow |
| `REORG` | Force file reorganization |
| `LOAD <filename>` | Import records from a text file |
| `BATCH <filename>` | Execute commands from a text file |
| `GENRANDOM <count>` | Attempt to insert randomly generated records |
| `EXIT` | Close the program |

An input file for `LOAD` uses one record per line, with a record key, student ID, name without spaces (up to 31 characters), and five yearly grade averages.

```text
10 1001 Student_1 4.5 4.0 5.0 4.0 4.5
20 1002 Student_2 3.0 3.5 3.0 3.5 3.0
```

Each run starts with empty storage files. The program creates or truncates `index.bin`, `data_main.bin` and `data_overflow.bin` in the current directory.

## Storage organization

| Component | Purpose |
| --- | --- |
| Main data file | Pages containing records ordered by key |
| Index file | Entries with the first key and page number for each main page |
| Overflow file | Records inserted when their target page is full, connected by overflow pointers |

The index is searched by key to identify a main page. Overflow chains allow insertion between existing keys without immediately rebuilding the main file. Reorganization traverses the main records and overflow chains to create new main pages, rebuild the index and clear the overflow area.

`IndexedFile` implements these operations. `BlockFile` handles binary page I/O, and `IndexedRecord` defines the serialized student record, search key and overflow pointer.

### Configuration

The following compile-time constants control storage behavior.

| Parameter | Default | Source |
| --- | ---: | --- |
| Records per page | 8 | [BlockFile.h](src/BlockFile.h) |
| Target page fill after reorganization (`ALFA`) | 0.75 (6 of 8 slots) | [IndexedFile.h](src/IndexedFile.h) |
| Overflow size threshold (`REORG_LIMIT`) | 0.25 of main page capacity | [IndexedFile.h](src/IndexedFile.h) |

## Experimental results

The original coursework report presents two insertion experiments using 500 generated records and **10 records per page**, a different page size from the current source default.

**Experiment 1 — target page fill**, with a fixed 40% reorganization threshold.

| Target page fill | Reads | Writes | Total I/O |
| ---: | ---: | ---: | ---: |
| 20% | 2,464 | 1,106 | 3,570 |
| 40% | 2,421 | 1,124 | 3,545 |
| 60% | 2,517 | 1,201 | 3,718 |
| 80% | 2,541 | 1,151 | 3,692 |

**Experiment 2 — reorganization threshold**, with a fixed 70% target page fill.

| Reorganization threshold | Reads | Writes | Total I/O |
| ---: | ---: | ---: | ---: |
| 20% | 2,597 | 1,226 | 3,823 |
| 40% | 2,550 | 1,196 | 3,746 |
| 60% | 2,394 | 1,144 | 3,538 |
| 80% | 2,915 | 1,164 | 4,079 |

In these experiments, the lowest measured I/O was obtained at a 40% target page fill and a 60% reorganization threshold, respectively. The results describe the tested settings and workload.

[Full coursework report (PDF, Polish)](docs/report.pdf) · [LaTeX source](docs/report.tex)
