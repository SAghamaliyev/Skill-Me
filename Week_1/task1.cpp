    #include "task1.h"

    #include <iostream>
    #include <iomanip>
    #include <set>
    #include <string>
    #include <sstream>

    using namespace std;

    Database::CommandResult Database::processCommand(const string& userInput) {
        istringstream stream(userInput);
        string command;

        stream >> command;

        if (command == "INSERT") {
            return insertRecord(stream);
        }
        else if (command == "SELECT") {
            stream >> command;

            if (command == "ALL") {
                return selectAll(stream);
            }

            return CommandResult::UNKNOWN_COMMAND;
        }
        else if (command == "QUIT") {
            return quit(stream);
        }
        else if (command == "HELP") {
            return help(stream);
        }

        return CommandResult::UNKNOWN_COMMAND;
    }

    Database::CommandResult Database::insertRecord(istringstream& stream) {
        string token;
        map<string, string> record;

        while (stream >> token) {
            string::size_type position = token.find('=');

            if (position == string::npos) {
                return CommandResult::MISSING_EQUAL_SIGN;
            }
            else if (position == 0) {
                return CommandResult::MISSING_KEY;
            }
            else if (position == token.size() - 1) {
                return CommandResult::MISSING_VALUE;
            }

            string key = token.substr(0, position);
            string value = token.substr(position + 1);

            if (record.find(key) != record.end()) {
                return CommandResult::DUPLICATE_KEY;
            }

            record.insert({key, value});
        }

        if (record.empty()) {
            return CommandResult::EMPTY_FIELDS;
        }

        // Insert the record only after validating all fields.
        m_records.push_back(record);

        return CommandResult::SUCCESS;
    }

    Database::CommandResult Database::selectAll(istringstream& stream) {
        string token;

        if (stream >> token) {
            return CommandResult::UNKNOWN_COMMAND;
        }

        if (m_records.empty()) {
            cout << "The table is empty.\n";
            return CommandResult::SUCCESS;
        }

        set<string> columns;

        // Collect unique column names.
        for (const auto& record : m_records) {
            for (const auto& field : record) {
                columns.insert(field.first);
            }
        }

        // Print column names.
        for (const auto& column : columns) {
            cout << left << setw(15) << column;
        }

        cout << '\n';

        // Print records.
        for (const auto& record : m_records) {
            for (const auto& column : columns) {
                auto field = record.find(column);

                if (field != record.end()) {
                    cout << setw(15) << field->second;
                }
                else {
                    cout << setw(15) << "-";
                }
            }

            cout << '\n';
        }

        return CommandResult::SUCCESS;
    }

    Database::CommandResult Database::quit(istringstream& stream) {
        string token;

        if (stream >> token) {
            return CommandResult::UNKNOWN_COMMAND;
        }

        cout << "Quitting the program. Have a nice day :)\n";

        return CommandResult::QUIT;
    }

    Database::CommandResult Database::help(istringstream& stream) {
        string token;

        if (stream >> token) {
            return CommandResult::UNKNOWN_COMMAND;
        }

        cout << "\nAvailable commands:\n";
        cout << "INSERT key=value ... - Insert a new record\n";
        cout << "SELECT ALL           - Display all records\n";
        cout << "HELP                 - Display available commands\n";
        cout << "QUIT                 - Exit the program\n";

        cout << "\nExample:\n";
        cout << "INSERT name=John age=21 city=Baku\n\n";

        return CommandResult::SUCCESS;
    }

    int main() {
        Database database;
        string userInput;

        cout << "Welcome to Tiny Database!\n";
        cout << "Type HELP to see available commands.\n\n";

        cout << "db> ";

        while (getline(cin, userInput)) {
            switch (database.processCommand(userInput)) {
                case Database::CommandResult::QUIT:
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