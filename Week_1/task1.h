#pragma once

#include <map>
#include <vector>
#include <string>
#include <sstream>

class Database {
public:
    enum class CommandResult {
        QUIT,
        SUCCESS,
        UNKNOWN_COMMAND,
        MISSING_EQUAL_SIGN,
        MISSING_VALUE,
        MISSING_KEY,
        EMPTY_FIELDS,
        DUPLICATE_KEY
    };

    CommandResult processCommand(const std::string& userInput);

private:
    std::vector<std::map<std::string, std::string>> m_records;

    CommandResult insertRecord(std::istringstream& stream);
    CommandResult selectAll(std::istringstream& stream);
    CommandResult quit(std::istringstream& stream);
    CommandResult help(std::istringstream& stream);
};