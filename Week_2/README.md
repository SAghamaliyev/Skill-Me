# DataVault — Week 2

A small C++11 in-memory database developed for the Skill-Me DSA internship. Records are stored in a `std::vector` of `std::map<std::string, std::string>` objects. Each record can have different fields.

## Build and run

Requires a C++11-compatible compiler (GCC or MinGW).

```bash
g++ -std=c++11 -Wall -Wextra -Wpedantic task1.cpp -o datavault
./datavault
```

On Windows PowerShell:

```powershell
g++ -std=c++11 -Wall -Wextra -Wpedantic task1.cpp -o datavault.exe
.\datavault.exe
```

## Commands

| Command | Description |
| --- | --- |
| `INSERT key=value ...` | Insert a new record. |
| `SELECT ALL` | Display all records. |
| `SELECT WHERE key=value` | Display matching records only. |
| `UPDATE WHERE key=value SET field=value` | Update all matching records in place. |
| `DELETE WHERE key=value` | Delete all matching records. |
| `HELP` | Display available commands. |
| `QUIT` | Save the table and exit. |

Multiple conditions can be joined using `AND` in SELECT, UPDATE and DELETE. Multiple changes after SET are also joined using AND. Commands are uppercase, and field names and values are case-sensitive. Fields cannot contain whitespace in interactive input; values may contain additional equals signs. Duplicate keys and malformed commands are rejected before any changes are applied. Updating a missing field creates it.

## Example

```text
INSERT name=John age=21 city=Baku
INSERT name=Asha age=21 city=Baku
INSERT name=Alex age=22 city=London
SELECT WHERE age=21
SELECT WHERE age=21 AND name=Asha
UPDATE WHERE name=John SET age=23
DELETE WHERE name=Alex
SELECT ALL
QUIT
```

After restarting, John (age 23) and Asha (age 21) will still be present.

## File format and persistence

The program automatically loads `table.txt` from the working directory if it exists. QUIT saves the current table to the same file. EOF without QUIT does not save changes. Each line is a record, with semicolon-separated fields written as key=value:

```text
age=23;city=Baku;name=John
age=21;city=Baku;name=Asha
```

The file is plain text. Backslash, semicolon and equals sign inside fields are escaped with a backslash (`\\`, `\;`, `\=`). For example, a value `A;B` is stored as `A\;B`. An empty table is represented by an empty file. Loading replaces the table only after the whole file has been validated. If startup loading fails, the program exits without overwriting the original file. Saving writes to `table.txt.tmp` before replacing the existing save; on failure QUIT reports an error and leaves the session open for retry. This is a local, single-process database, not a concurrent or crash-durable storage system.

## Architecture

- `task1.h`: Database class, command types, Command struct and method declarations.
- `task1.cpp`: parser, command execution, record storage and persistence, table output, main loop.
- `test.py`: automated regression tests (optional; Python 3 and g++ required).

`processCommand()` validates the input through `parseCommand()` before calling `executeCommand()`. `findMatchingIndexes()` is shared by SELECT, UPDATE and DELETE. DELETE compacts the vector and erases its unused tail, preserving the relative order of surviving records. UPDATE changes maps in place. SELECT ALL and SELECT WHERE share `printRecords()`.

For n records, k conditions and at most m fields per record, filtering costs O(n k log m), ignoring string comparison costs. Deletion adds a linear compaction pass and uses O(n) auxiliary index storage in the worst case.

## Tests

```bash
python test.py
```

The tests compile the program with strict warnings and use isolated temporary directories. They cover Week 1 commands, SELECT/UPDATE/DELETE, AND conditions, malformed commands, no matches, restart persistence, empty tables, escaping, malformed save files and failed saves.
