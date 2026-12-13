#pragma once

#include <cstddef>
#include <map>
#include <vector>
#include <string>
#include <sstream>

class Database {
public:
    enum class CommandResult {
        QUIT, SUCCESS, UNKNOWN_COMMAND, MISSING_EQUAL_SIGN,
        MISSING_VALUE, MISSING_KEY, EMPTY_FIELDS, DUPLICATE_KEY
    };

    bool saveTable(const std::string& path) const;
    bool loadTable(const std::string& path);

    CommandResult processCommand(const std::string& userInput);

private:
    using Record = std::map<std::string, std::string>;
    using IndexList = std::vector<std::size_t>;

    enum class CommandType { INSERT, SELECT_ALL, SELECT_WHERE, UPDATE_WHERE, DELETE_WHERE, HELP, QUIT };

    struct Command {
        CommandType type = CommandType::HELP;
        Record conditions;
        Record fields;
    };

    std::vector<Record> m_records;

    CommandResult parseCommand(std::istringstream& stream, Command& command) const;
    CommandResult parseField(const std::string& token, Record& fields) const;
    CommandResult parseFields(std::istringstream& stream, Record& fields,
                              bool requireAnd, bool stopAtSet = false) const;
    CommandResult executeCommand(const Command& command);

    IndexList findMatchingIndexes(const Record& conditions) const;
    void insertRecord(const Record& record);
    void selectAll() const;
    void selectWhere(const Record& conditions) const;
    void updateWhere(const Record& conditions, const Record& changes);
    void deleteWhere(const Record& conditions);
    void printRecords(const IndexList& indexes) const;
    void help() const;
};