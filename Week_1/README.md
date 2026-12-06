# Tiny Database

A simple in-memory database written in C++. It allows users to insert and view records through a command-line interface.

## Features

- Insert records using key-value pairs.
- Display all records in a formatted table.
- Support an arbitrary number of fields per record.
- Detect invalid commands, empty fields and duplicate keys.
- Interactive command-line interface.

## Data Structure

The database uses `std::vector<std::map<std::string, std::string>>`.

Each map represents a single record, while the vector stores all records.

## Build and Run

Requires a C++11 or newer compiler.

```bash
g++ -std=c++11 task1.cpp -o task1
```

Windows:

```powershell
.\task1.exe
```

Linux:

```bash
./task1
```

## Supported Commands

| Command | Description |
|---|---|
| `INSERT key=value ...` | Insert a new record |
| `SELECT ALL` | Display all records |
| `HELP` | Show available commands |
| `QUIT` | Exit the program |

## Usage Example

```text
db> INSERT name=John age=21
db> INSERT name=Alex age=19 city=Baku
db> SELECT ALL

age            city           name
21             -              John
19             Baku           Alex
```

## Command Rules

- Commands are case-sensitive.
- Fields must follow the `key=value` format.
- Keys and values cannot be empty.
- Duplicate keys within a record are not allowed.
- Fields must be separated by whitespace.

## Stretch Goal

The database supports an arbitrary number of fields with different keys across records. Missing fields are displayed as `-`.

## Limitations

- Data is stored in memory and lost when the program exits.
- Keys and values cannot contain whitespace.
- Columns have a fixed minimum width of 15 characters.