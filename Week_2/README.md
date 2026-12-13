# DataVault — Week 2

A small C++11 in-memory database developed for the Skill-Me DSA internship. Records are stored in a `std::vector` of `std::map<std::string, std::string>` objects. Each record can have different fields.

## Build and run

Requires a C++11-compatible compiler (GCC or MinGW).

```bash
g++ -std=c++11 -Wall -Wextra -Wpedantic task2.cpp -o datavault
./datavault
```

On Windows PowerShell:

```powershell
g++ -std=c++11 -Wall -Wextra -Wpedantic task2.cpp -o datavault.exe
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

The file is plain text. Backslash, semicolon and equals sign inside fields are escaped with a backslash (`\\`, `\;`, `\=`). For example, a value `A;B` is stored as `A\;B`. An empty table is represented by an empty file. If the file is invalid, the program reports the error and exits. Saving writes to `table.txt.tmp` before replacing the save. If saving fails, the session stays open so you can retry QUIT.
