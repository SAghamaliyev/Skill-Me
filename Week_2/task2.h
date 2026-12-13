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

    bool saveTable(std::string path);
    bool loadTable(std::string path);

    CommandResult processCommand(std::string userInput);

private:
    using Record = std::map<std::string, std::string>;

    std::vector<Record> m_records;

    CommandResult parseField(std::string& token, Record& fields);
    CommandResult parseFields(std::istringstream& stream, Record& fields,
                              bool requireAnd, bool stopAtSet = false);

    bool matches(Record& record, Record& conditions);
    std::vector<std::size_t> findMatchingIndexes(Record& conditions);
    void selectAll();
    void selectWhere(Record& conditions);
    void updateWhere(Record& conditions, Record& changes);
    void deleteWhere(Record& conditions);
    void printRecords(std::vector<std::size_t>& indexes);
    void help();
};
