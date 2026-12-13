#include "task2.h"

#include <iostream>
#include <iomanip>
#include <algorithm>
#include <numeric>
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

Database::CommandResult Database::processCommand(const string& userInput) {
    istringstream stream(userInput);
    Command command;

    CommandResult result = parseCommand(stream, command);
    if (result != CommandResult::SUCCESS) {
        return result;
    }

    return executeCommand(command);
}

Database::CommandResult Database::parseCommand(istringstream& stream, Command& command) const {
    string token;
    if (!(stream >> token)) {
        return CommandResult::UNKNOWN_COMMAND;
    }

    if (token == "INSERT") {
        command.type = CommandType::INSERT;
        return parseFields(stream, command.fields, false);
    }
    else if (token == "SELECT") {
        if (!(stream >> token)) {
            return CommandResult::UNKNOWN_COMMAND;
        }

        if (token == "ALL") {
            command.type = CommandType::SELECT_ALL;
        }
        else if (token == "WHERE") {
            command.type = CommandType::SELECT_WHERE;
            return parseFields(stream, command.conditions, true);
        }
        else {
            return CommandResult::UNKNOWN_COMMAND;
        }
    }
    else if (token == "UPDATE") {
        if (!(stream >> token) || token != "WHERE") {
            return CommandResult::UNKNOWN_COMMAND;
        }

        command.type = CommandType::UPDATE_WHERE;
        CommandResult result = parseFields(stream, command.conditions, true, true);
        if (result != CommandResult::SUCCESS) {
            return result;
        }

        return parseFields(stream, command.fields, true);
    }
    else if (token == "DELETE") {
        if (!(stream >> token) || token != "WHERE") {
            return CommandResult::UNKNOWN_COMMAND;
        }
        command.type = CommandType::DELETE_WHERE;
        return parseFields(stream, command.conditions, true);
    }
    else if (token == "HELP") {
        command.type = CommandType::HELP;
    }
    else if (token == "QUIT") {
        command.type = CommandType::QUIT;
    }
    else {
        return CommandResult::UNKNOWN_COMMAND;
    }

    // SELECT ALL, HELP and QUIT do not accept arguments.
    if (stream >> token) {
        return CommandResult::UNKNOWN_COMMAND;
    }

    return CommandResult::SUCCESS;
}

Database::CommandResult Database::parseField(const string& token, Record& fields) const {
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

    if (!fields.emplace(key, value).second) {
        return CommandResult::DUPLICATE_KEY;
    }

    return CommandResult::SUCCESS;
}

Database::CommandResult Database::parseFields(istringstream& stream, Record& fields,
                                               bool requireAnd, bool stopAtSet) const {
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

Database::CommandResult Database::executeCommand(const Command& command) {
    switch (command.type) {
        case CommandType::INSERT:
            insertRecord(command.fields);
            break;
        case CommandType::SELECT_ALL:
            selectAll();
            break;
        case CommandType::SELECT_WHERE:
            selectWhere(command.conditions);
            break;
        case CommandType::UPDATE_WHERE:
            updateWhere(command.conditions, command.fields);
            break;
        case CommandType::DELETE_WHERE:
            deleteWhere(command.conditions);
            break;
        case CommandType::HELP:
            help();
            break;
        case CommandType::QUIT:
            return CommandResult::QUIT;
    }
    return CommandResult::SUCCESS;
}

Database::IndexList Database::findMatchingIndexes(const Record& conditions) const {
    IndexList found_indexes;
    if (conditions.empty()) {
        return found_indexes;
    }

    for (size_t index = 0; index < m_records.size(); ++index) {
        const auto& record = m_records[index];
        bool found = true;

        for (const auto& condition : conditions) {
            auto field = record.find(condition.first);
            if (field == record.end() || field->second != condition.second) {
                found = false;
                break;
            }
        }

        if (found) {
            found_indexes.push_back(index);
        }
    }
    return found_indexes;
}

void Database::insertRecord(const Record& record) {
    m_records.push_back(record);
}

void Database::selectAll() const {
    if (m_records.empty()) {
        cout << "The table is empty.\n";
        return;
    }

    IndexList indexes(m_records.size());
    iota(indexes.begin(), indexes.end(), size_t(0));
    printRecords(indexes);
}

void Database::selectWhere(const Record& conditions) const {
    IndexList indexes = findMatchingIndexes(conditions);
    if (indexes.empty()) {
        cout << "No matching records found.\n";
        return;
    }

    printRecords(indexes);
    cout << indexes.size() << " record(s) found.\n";
}

void Database::updateWhere(const Record& conditions, const Record& changes) {
    IndexList indexes = findMatchingIndexes(conditions);

    for (auto index : indexes) {
        for (const auto& change : changes) {
            m_records[index][change.first] = change.second;
        }
    }
    cout << indexes.size() << " record(s) updated.\n";
}

void Database::deleteWhere(const Record& conditions) {
    IndexList indexes = findMatchingIndexes(conditions);
    // Compact surviving records once, preserving their order.
    size_t nextMatch = 0;
    size_t write = 0;
    for (size_t read = 0; read < m_records.size(); ++read) {
        if (nextMatch < indexes.size() && indexes[nextMatch] == read) {
            ++nextMatch;
            continue;
        }
        if (write != read) {
            m_records[write] = move(m_records[read]);
        }
        ++write;
    }
    m_records.erase(m_records.begin() + write, m_records.end());
    cout << indexes.size() << " record(s) deleted.\n";
}

void Database::printRecords(const IndexList& indexes) const {
    // Collect column names and calculate their display widths.
    map<string, size_t> columns;
    for (auto index : indexes) {
        for (const auto& field : m_records[index]) {
            size_t& width = columns[field.first];
            width = max(width, max(field.first.size(), field.second.size()));
        }
    }

    for (const auto& column : columns) {
        cout << left << setw(static_cast<int>(max(size_t(15), column.second + 2)))
             << column.first;
    }
    cout << '\n';

    for (auto index : indexes) {
        const auto& record = m_records[index];
        for (const auto& column : columns) {
            auto field = record.find(column.first);
            cout << left << setw(static_cast<int>(max(size_t(15), column.second + 2)))
                 << (field != record.end() ? field->second : "-");
        }
        cout << '\n';
    }
}

void Database::help() const {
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

// Escape delimiters so existing valid input can be saved without data loss.
namespace {
string encode(const string& value) {
    string result;
    for (char ch : value) {
        if (ch == '\\' || ch == ';' || ch == '=') result += '\\';
        result += ch;
    }
    return result;
}
}

bool Database::saveTable(const string& path) const {
    const string temporary = path + ".tmp";
    ofstream file(temporary, ios::binary | ios::trunc);
    if (!file) return false;

    for (const auto& record : m_records) {
        bool first = true;
        for (const auto& field : record) {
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

bool Database::loadTable(const string& path) {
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
    const string path = "table.txt";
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