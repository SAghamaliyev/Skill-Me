#include "task2.h"

#include <iostream>
#include <iomanip>
#include <algorithm>
#include <fstream>
#include <utility>
#include <cstdio>
#include <cerrno>
#include <sys/stat.h>
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif

using namespace std;

Database::CommandResult Database::processCommand(string userInput) {
    istringstream stream(userInput);
    string command;
    string token;
    stream >> command;

    if (command == "INSERT") {
        Record fields;
        CommandResult result = parseFields(stream, fields, false);
        if (result == CommandResult::SUCCESS) {
            m_records.push_back(fields);
        }
        return result;
    }

    if (command == "SELECT") {
        stream >> token;
        if (token == "ALL") {
            if (stream >> token) {
                return CommandResult::UNKNOWN_COMMAND;
            }
            selectAll();
            return CommandResult::SUCCESS;
        }
        if (token == "WHERE") {
            Record conditions;
            CommandResult result = parseFields(stream, conditions, true);
            if (result == CommandResult::SUCCESS) {
                selectWhere(conditions);
            }
            return result;
        }
        return CommandResult::UNKNOWN_COMMAND;
    }

    if (command == "UPDATE") {
        if (!(stream >> token) || token != "WHERE") {
            return CommandResult::UNKNOWN_COMMAND;
        }

        Record conditions;
        CommandResult result = parseFields(stream, conditions, true, true);
        if (result != CommandResult::SUCCESS) {
            return result;
        }

        Record changes;
        result = parseFields(stream, changes, true);
        if (result == CommandResult::SUCCESS) {
            updateWhere(conditions, changes);
        }
        return result;
    }

    if (command == "DELETE") {
        if (!(stream >> token) || token != "WHERE") {
            return CommandResult::UNKNOWN_COMMAND;
        }

        Record conditions;
        CommandResult result = parseFields(stream, conditions, true);
        if (result == CommandResult::SUCCESS) {
            deleteWhere(conditions);
        }
        return result;
    }

    if (stream >> token) {
        return CommandResult::UNKNOWN_COMMAND;
    }
    if (command == "HELP") {
        help();
        return CommandResult::SUCCESS;
    }
    if (command == "QUIT") {
        return CommandResult::QUIT;
    }

    return CommandResult::UNKNOWN_COMMAND;
}

Database::CommandResult Database::parseField(string& token, Record& fields) {
    size_t position = token.find('=');

    if (position == string::npos) {
        return CommandResult::MISSING_EQUAL_SIGN;
    }
    if (position == 0) {
        return CommandResult::MISSING_KEY;
    }
    if (position == token.size() - 1) {
        return CommandResult::MISSING_VALUE;
    }

    string key = token.substr(0, position);
    string value = token.substr(position + 1);

    if (fields.find(key) != fields.end()) {
        return CommandResult::DUPLICATE_KEY;
    }
    fields[key] = value;

    return CommandResult::SUCCESS;
}

Database::CommandResult Database::parseFields(istringstream& stream, Record& fields,
                                              bool requireAnd, bool stopAtSet) {
    string token;
    bool expectField = true;

    while (stream >> token) {
        if (stopAtSet && token == "SET") {
            if (fields.empty()) {
                return CommandResult::EMPTY_FIELDS;
            }
            return expectField ? CommandResult::UNKNOWN_COMMAND : CommandResult::SUCCESS;
        }

        if (requireAnd && token == "AND") {
            if (expectField) {
                return CommandResult::UNKNOWN_COMMAND;
            }
            expectField = true;
            continue;
        }

        if (requireAnd && !expectField) {
            return CommandResult::UNKNOWN_COMMAND;
        }

        CommandResult result = parseField(token, fields);
        if (result != CommandResult::SUCCESS) {
            return result;
        }
        expectField = false;
    }

    if (fields.empty()) {
        return CommandResult::EMPTY_FIELDS;
    }
    if (stopAtSet || (requireAnd && expectField)) {
        return CommandResult::UNKNOWN_COMMAND;
    }

    return CommandResult::SUCCESS;
}

bool Database::matches(Record& record, Record& conditions) {
    for (auto& condition : conditions) {
        auto field = record.find(condition.first);
        if (field == record.end() || field->second != condition.second) {
            return false;
        }
    }
    return true;
}

vector<size_t> Database::findMatchingIndexes(Record& conditions) {
    vector<size_t> indexes;
    for (size_t index = 0; index < m_records.size(); ++index) {
        if (matches(m_records[index], conditions)) {
            indexes.push_back(index);
        }
    }
    return indexes;
}

void Database::selectAll() {
    if (m_records.empty()) {
        cout << "The table is empty.\n";
        return;
    }

    vector<size_t> indexes;
    for (size_t index = 0; index < m_records.size(); ++index) {
        indexes.push_back(index);
    }
    printRecords(indexes);
}

void Database::selectWhere(Record& conditions) {
    vector<size_t> indexes = findMatchingIndexes(conditions);
    if (indexes.empty()) {
        cout << "No matching records found.\n";
        return;
    }

    printRecords(indexes);
    cout << indexes.size() << " record(s) found.\n";
}

void Database::updateWhere(Record& conditions, Record& changes) {
    size_t updated = 0;
    for (auto& record : m_records) {
        if (matches(record, conditions)) {
            for (auto& change : changes) {
                record[change.first] = change.second;
            }
            ++updated;
        }
    }
    cout << updated << " record(s) updated.\n";
}

void Database::deleteWhere(Record& conditions) {
    size_t kept = 0;
    for (size_t index = 0; index < m_records.size(); ++index) {
        if (matches(m_records[index], conditions)) {
            continue;
        }
        if (kept != index) {
            m_records[kept] = move(m_records[index]);
        }
        ++kept;
    }
    size_t deleted = m_records.size() - kept;
    m_records.resize(kept);
    cout << deleted << " record(s) deleted.\n";
}

void Database::printRecords(vector<size_t>& indexes) {
    map<string, size_t> columns;
    for (auto index : indexes) {
        for (auto& field : m_records[index]) {
            size_t width = max(field.first.size(), field.second.size()) + 2;
            size_t& columnWidth = columns[field.first];
            columnWidth = max(columnWidth, max(size_t(15), width));
        }
    }

    for (auto& column : columns) {
        cout << left << setw(static_cast<int>(column.second)) << column.first;
    }
    cout << '\n';

    for (auto index : indexes) {
        Record& record = m_records[index];
        for (auto& column : columns) {
            auto field = record.find(column.first);
            cout << left << setw(static_cast<int>(column.second))
                 << (field != record.end() ? field->second : "-");
        }
        cout << '\n';
    }
}

void Database::help() {
    cout << "\nAvailable commands:\n";
    cout << "INSERT key=value ... - Insert a new record\n";
    cout << "SELECT ALL - Display all records\n";
    cout << "SELECT WHERE key=value [AND key=value ...] - Display matching records\n";
    cout << "UPDATE WHERE key=value [AND key=value ...] SET key=value [AND key=value ...]\n";
    cout << "DELETE WHERE key=value [AND key=value ...] - Delete matching records\n";
    cout << "HELP - Display available commands\n";
    cout << "QUIT - Save and exit the program\n";
    cout << "\nExample:\nINSERT name=John age=21 city=Baku\n\n";
}

namespace {
string encode(string value) {
    string result;
    for (char ch : value) {
        if (ch == '\\' || ch == ';' || ch == '=') result += '\\';
        result += ch;
    }
    return result;
}
}

bool Database::saveTable(string path) {
    string temporary = path + ".tmp";
    ofstream file(temporary, ios::binary | ios::trunc);
    if (!file) return false;

    for (auto& record : m_records) {
        bool first = true;
        for (auto& field : record) {
            if (!first) file << ';';
            file << encode(field.first) << '=' << encode(field.second);
            first = false;
        }
        file << '\n';
    }
    file.close();
    if (!file) {
        remove(temporary.c_str());
        return false;
    }
#ifdef _WIN32
    bool replaced = MoveFileExA(temporary.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING) != 0;
#else
    bool replaced = rename(temporary.c_str(), path.c_str()) == 0;
#endif
    if (!replaced) remove(temporary.c_str());
    return replaced;
}

bool Database::loadTable(string path) {
    ifstream file(path, ios::binary);
    if (!file) return false;

    vector<Record> loaded;
    string line;
    while (getline(file, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) return false;
        Record record;
        string key, value;
        bool inValue = false;
        bool escaped = false;
        // A synthetic delimiter commits the last field as well.
        for (size_t i = 0; i <= line.size(); ++i) {
            if (i == line.size() && escaped) return false;
            char ch = i == line.size() ? ';' : line[i];
            if (escaped) {
                if (ch != '\\' && ch != ';' && ch != '=') return false;
                (inValue ? value : key) += ch;
                escaped = false;
            } else if (ch == '\\') {
                escaped = true;
            } else if (ch == '=' && !inValue) {
                inValue = true;
            } else if (ch == ';') {
                if (!inValue || key.empty() || value.empty() ||
                    !record.emplace(key, value).second) return false;
                key.clear();
                value.clear();
                inValue = false;
            } else {
                (inValue ? value : key) += ch;
            }
        }
        loaded.push_back(move(record));
    }
    if (file.bad() || !file.eof()) return false;
    m_records.swap(loaded);
    cout << m_records.size() << " record(s) loaded.\n";
    return true;
}

int main() {
    Database database;
    string userInput;
    string path = "table.txt";
    struct stat info;
    if (stat(path.c_str(), &info) == 0) {
        if (!database.loadTable(path)) {
            cerr << "Error: Could not load table. Existing file left unchanged.\n";
            return 1;
        }
    } else if (errno != ENOENT) {
        cerr << "Error: Could not access save file.\n";
        return 1;
    }

    cout << "Welcome to Tiny Database!\n";
    cout << "Type HELP to see available commands.\n\n";

    cout << "db> ";

    while (getline(cin, userInput)) {
        switch (database.processCommand(userInput)) {
            case Database::CommandResult::QUIT:
                if (!database.saveTable(path)) {
                    cerr << "Error: Could not save table. Try QUIT again.\n";
                    break;
                }
                cout << "Table saved. Quitting the program. Have a nice day :)\n";
                return 0;

            case Database::CommandResult::SUCCESS:
                break;

            case Database::CommandResult::MISSING_EQUAL_SIGN:
                cout << "Error: Missing '=' sign.\n";
                break;

            case Database::CommandResult::MISSING_KEY:
                cout << "Error: Missing key.\n";
                break;

            case Database::CommandResult::MISSING_VALUE:
                cout << "Error: Missing value.\n";
                break;

            case Database::CommandResult::UNKNOWN_COMMAND:
                cout << "Error: Unknown or invalid command.\n";
                break;

            case Database::CommandResult::EMPTY_FIELDS:
                cout << "Error: At least one field is required.\n";
                break;

            case Database::CommandResult::DUPLICATE_KEY:
                cout << "Error: Duplicate key.\n";
                break;
        }

        cout << "db> ";
    }

    return 0;
}
