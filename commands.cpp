#include <iostream>
#include <sstream>
#include <fstream>
#include <algorithm>
#include <string>
#include <vector>
#include <map>
#include <variant>
#include <cctype>
#include <string_view>
#include "commands.h"
#include "database.h"

extern std::string currentDatabase;
extern std::map<std::string, std::map<std::string, Table>> databases;

namespace {
    struct Condition {
        std::string column;
        std::string op;
        Value value;
        bool isOr;
    };

    bool evaluateCondition(const Row& row, const std::vector<Column>& columns, const std::vector<Condition>& conditions) {
        if (conditions.empty()) return true;

        bool result = false;
        bool firstCondition = true;

        for (const auto& cond : conditions) {
            int colIndex = -1;
            for (size_t i = 0; i < columns.size(); ++i) {
                if (columns[i].name == cond.column) {
                    colIndex = i;
                    break;
                }
            }
            if (colIndex == -1) continue;

            const Value& rowValue = row.values[colIndex];

            bool conditionResult;
            if (cond.op == "=") {
                if (std::holds_alternative<bool>(rowValue)) {
                    if (std::holds_alternative<bool>(cond.value)) {
                        conditionResult = (std::get<bool>(rowValue) == std::get<bool>(cond.value));
                    } else if (std::holds_alternative<std::string>(cond.value)) {
                        std::string val = std::get<std::string>(cond.value);
                        std::transform(val.begin(), val.end(), val.begin(), ::tolower);
                        conditionResult = (std::get<bool>(rowValue) == (val == "true"));
                    }
                } else if (std::holds_alternative<std::string>(rowValue)) {
                    if (std::holds_alternative<std::string>(cond.value)) {
                        std::string rowStr = std::get<std::string>(rowValue);
                        std::string condStr = std::get<std::string>(cond.value);
                        std::transform(rowStr.begin(), rowStr.end(), rowStr.begin(), ::tolower);
                        std::transform(condStr.begin(), condStr.end(), condStr.begin(), ::tolower);
                        conditionResult = (rowStr == condStr);
                    }
                } else {
                    conditionResult = (rowValue == cond.value);
                }
            } else if (cond.op == "!=") {
                if (std::holds_alternative<bool>(rowValue)) {
                    if (std::holds_alternative<bool>(cond.value)) {
                        conditionResult = (std::get<bool>(rowValue) != std::get<bool>(cond.value));
                    } else if (std::holds_alternative<std::string>(cond.value)) {
                        std::string val = std::get<std::string>(cond.value);
                        std::transform(val.begin(), val.end(), val.begin(), ::tolower);
                        conditionResult = (std::get<bool>(rowValue) != (val == "true"));
                    }
                } else if (std::holds_alternative<std::string>(rowValue)) {
                    if (std::holds_alternative<std::string>(cond.value)) {
                        std::string rowStr = std::get<std::string>(rowValue);
                        std::string condStr = std::get<std::string>(cond.value);
                        std::transform(rowStr.begin(), rowStr.end(), rowStr.begin(), ::tolower);
                        std::transform(condStr.begin(), condStr.end(), condStr.begin(), ::tolower);
                        conditionResult = (rowStr != condStr);
                    }
                } else {
                    conditionResult = (rowValue != cond.value);
                }
            } else if (cond.op == ">") {
                conditionResult = (rowValue > cond.value);
            } else if (cond.op == "<") {
                conditionResult = (rowValue < cond.value);
            } else if (cond.op == ">=") {
                conditionResult = (rowValue >= cond.value);
            } else if (cond.op == "<=") {
                conditionResult = (rowValue <= cond.value);
            } else {
                conditionResult = false;
            }

            if (firstCondition) {
                result = conditionResult;
                firstCondition = false;
            } else {
                if (cond.isOr) {
                    result = result || conditionResult;
                } else {
                    result = result && conditionResult;
                }
            }
        }

        return result;
    }

    std::vector<Condition> parseWhereClause(const std::string& whereStr) {
        std::vector<Condition> conditions;
        std::istringstream iss(whereStr);
        std::string token;
        bool isOr = false;

        while (iss >> token) {
            if (token == "OR") {
                isOr = true;
                continue;
            } else if (token == "AND") {
                isOr = false;
                continue;
            }

            Condition cond;
            cond.column = token;
            cond.isOr = isOr;

            iss >> cond.op;

            std::string value;
            iss >> value;

            if (!value.empty()) {
                if (value[0] == '\'') {
                    std::cout << "Error: Single quotes are not supported. Please use double quotes for string values.\n";
                    return {};
                } else if (value[0] == '"') {
                    std::string quotedValue = value;
                    while (!quotedValue.empty() && quotedValue.back() != '"') {
                        std::string next;
                        if (iss >> next) {
                            quotedValue += " " + next;
                        } else {
                            break;
                        }
                    }
                    if (quotedValue.size() >= 2) {
                        value = quotedValue.substr(1, quotedValue.size() - 2);
                    }
                }
            }

            try {
                cond.value = std::stoi(value);
            } catch (...) {
                cond.value = value;
            }

            conditions.push_back(cond);
        }

        return conditions;
    }

    bool validateDatabaseSelected() {
    if (currentDatabase.empty()) {
        std::cout << "No database selected. Use: USE <name>\n";
            return false;
    }
        return true;
    }

    bool validateDatabaseExists(const std::string& dbName) {
        if (databases.find(dbName) == databases.end()) {
            std::cout << "Database '" << dbName << "' does not exist.\n";
            return false;
        }
        return true;
    }

    bool validateTableExists(const std::string& tableName) {
        if (!validateDatabaseSelected()) return false;

        const auto& db = databases[currentDatabase];
        if (db.find(tableName) == db.end()) {
            std::cout << "Table '" << tableName << "' does not exist.\n";
            return false;
        }
        return true;
    }

    bool isValidColumnType(const std::string& type, const std::string& value = "") {
        if (type == "int") {
            if (value.empty()) return true;
            try {
                std::stoi(value);
                return true;
            } catch (...) {
                std::cout << "Invalid integer value: '" << value << "'\n";
                return false;
            }
        } else if (type == "boolean") {
            if (value.empty()) return true;
            std::string lowerValue = value;
            std::transform(lowerValue.begin(), lowerValue.end(), lowerValue.begin(), ::tolower);
            if (lowerValue == "true" || lowerValue == "false") {
                return true;
            }
            std::cout << "Invalid boolean value: '" << value << "'. Expected: true or false\n";
            return false;
        } else if (type == "string") {
            return true;
        }
        std::cout << "Invalid column type: '" << type << "'. Supported types are: int, string, boolean\n";
        return false;
    }

    void printInvalidTypeError(const std::string& type) {
        std::cout << "Invalid column type: '" << type << "'. Supported types are: int, string, boolean\n";
    }

    void printInvalidBooleanError(const std::string& value) {
        std::cout << "Invalid boolean value: '" << value << "'. Expected: true or false\n";
    }

    std::vector<Column> parseColumns(const std::string& columnsStr) {
        std::vector<Column> columns;
        std::istringstream colStream(columnsStr);
        std::string colDef;

        while (std::getline(colStream, colDef, ',')) {
            std::string_view view(colDef);
            auto start = view.find_first_not_of(" \t");
            auto end = view.find_last_not_of(" \t");
            if (start == std::string_view::npos) continue;
            std::string trimmed(view.substr(start, end - start + 1));

            std::istringstream defStream(trimmed);
            std::string colName, colType, constraint;
            defStream >> colName >> colType;

            bool isPrimaryKey = false;
            while (defStream >> constraint) {
                if (constraint == "PRIMARY" && defStream >> constraint && constraint == "KEY") {
                    isPrimaryKey = true;
                }
            }

            if (colName.empty() || colType.empty()) {
                std::cout << "Invalid column: '" << colDef << "'\n";
                return {};
            }

            if (!isValidColumnType(colType)) {
                printInvalidTypeError(colType);
                return {};
            }

            columns.push_back(Column(colName, colType, isPrimaryKey));
        }
        return columns;
    }
}

CommandParts parseCommand(const std::string& input) {
    CommandParts parts;
    std::istringstream iss(input);

    iss >> parts.command;

    if (parts.command == "HELP" || parts.command == "help" || parts.command == "?") {
        parts.command = "HELP";
        return parts;
    } else if (parts.command == "EXAMPLES" || parts.command == "examples") {
        parts.command = "EXAMPLES";
        return parts;
    } else if (parts.command == "CREATE") {
        std::string next;
        iss >> next;
        if (next == "DATABASE") {
            parts.subcommand = "DATABASE";
            iss >> parts.name;
        } else if (next == "TABLE") {
            parts.subcommand = "TABLE";
            iss >> parts.name;
            std::getline(iss, parts.rest);
            size_t start = parts.rest.find_first_not_of(" \t");
            if (start != std::string::npos) {
                parts.rest = parts.rest.substr(start);
            }
        } else {
            parts.command = "INVALID";
        }
    } else if (parts.command == "ALTER") {
        std::string next;
        iss >> next;
        if (next != "TABLE") {
            parts.command = "INVALID";
            return parts;
        }
        iss >> parts.name;
        std::getline(iss, parts.rest);
        size_t start = parts.rest.find_first_not_of(" \t");
        if (start != std::string::npos) {
            parts.rest = parts.rest.substr(start);
        }
    } else if (parts.command == "USE") {
        iss >> parts.name;
    } else if (parts.command == "DROP") {
        std::string next;
        iss >> next;
        if (next == "DATABASE" || next == "TABLE") {
            parts.subcommand = next;
            iss >> parts.name;
        } else {
            parts.command = "INVALID";
        }
    } else if (parts.command == "INSERT") {
        std::string next;
        iss >> next;
        if (next != "INTO") {
            parts.command = "INVALID";
            return parts;
        }
        parts.subcommand = "INTO";
        iss >> parts.name;
        std::getline(iss, parts.rest);
        size_t start = parts.rest.find_first_not_of(" \t");
        if (start != std::string::npos) {
            parts.rest = parts.rest.substr(start);
        }
    } else if (parts.command == "SELECT") {
        std::string columns;
        std::getline(iss, columns, 'F');
        iss.unget();

        columns.erase(0, columns.find_first_not_of(" \t"));
        if (!columns.empty() && columns.back() == ',') {
            columns.pop_back();
        }

        std::string trimmedColumns = columns;
        trimmedColumns.erase(0, trimmedColumns.find_first_not_of(" \t"));
        trimmedColumns.erase(trimmedColumns.find_last_not_of(" \t") + 1);

        if (trimmedColumns == "*") {
            parts.subcommand = "*";
        } else {
            parts.subcommand = columns;
        }

        std::string from;
        iss >> from;
        if (from != "FROM") {
            parts.command = "INVALID";
            return parts;
        }
        iss >> parts.name;
        std::string where;
        iss >> where;
        if (where == "WHERE") {
            std::getline(iss, parts.rest);
            size_t start = parts.rest.find_first_not_of(" \t");
            if (start != std::string::npos) {
                parts.rest = parts.rest.substr(start);
            }
        }
    } else if (parts.command == "DESCRIBE") {
        std::string next;
        iss >> next;
        if (next != "TABLE") {
            parts.command = "INVALID";
            return parts;
        }
        iss >> parts.name;
    } else if (parts.command == "SAVE") {
        iss >> parts.name;
        std::getline(iss, parts.rest);
        size_t start = parts.rest.find_first_not_of(" \t");
        if (start != std::string::npos) {
            parts.rest = parts.rest.substr(start);
        }
    } else if (parts.command == "LOAD") {
        iss >> parts.name;
        std::getline(iss, parts.rest);
        size_t start = parts.rest.find_first_not_of(" \t");
        if (start != std::string::npos) {
            parts.rest = parts.rest.substr(start);
        }
    } else if (parts.command == "DELETE") {
        std::string next;
        iss >> next;
        if (next != "FROM") {
            parts.command = "INVALID";
            return parts;
        }
        iss >> parts.name;
        std::string where;
        iss >> where;
        if (where == "WHERE") {
            std::getline(iss, parts.rest);
            size_t start = parts.rest.find_first_not_of(" \t");
            if (start != std::string::npos) {
                parts.rest = parts.rest.substr(start);
            }
        }
    } else if (parts.command == "UPDATE") {
        iss >> parts.name;
        std::string set;
        iss >> set;
        if (set != "SET") {
            parts.command = "INVALID";
            return parts;
        }
        std::string setClause;
        std::getline(iss, setClause);
        size_t wherePos = setClause.find("WHERE");
        if (wherePos != std::string::npos) {
            parts.rest = setClause.substr(wherePos + 5);
            size_t start = parts.rest.find_first_not_of(" \t");
            if (start != std::string::npos) {
                parts.rest = parts.rest.substr(start);
            }
            setClause = setClause.substr(0, wherePos);
        }
        size_t end = setClause.find_last_not_of(" \t");
        if (end != std::string::npos) {
            setClause = setClause.substr(0, end + 1);
        }
        parts.subcommand = setClause;
    } else if (parts.command == "LU") {
        iss >> parts.name;
    } else {
        std::getline(iss, parts.rest);
        size_t start = parts.rest.find_first_not_of(" \t");
        if (start != std::string::npos) {
            parts.rest = parts.rest.substr(start);
        }
    }

    return parts;
}

void handle_create_database(const std::string& input) {
    auto parts = parseCommand(input);

    if (parts.name.empty()) {
        std::cout << "Syntax: CREATE DATABASE <name>\n";
            return;
        }

    if (databases.contains(parts.name)) {
        std::cout << "Database '" << parts.name << "' already exists.\n";
        return;
    }

    databases[parts.name] = {};
    std::cout << "Created database '" << parts.name << "'\n";
}

void handle_use_database(const std::string& input) {
    auto parts = parseCommand(input);

    if (parts.name.empty()) {
        std::cout << "Syntax: USE <name>\n";
        return;
    }

    if (!validateDatabaseExists(parts.name)) return;

    currentDatabase = parts.name;
    std::cout << "Now using database '" << parts.name << "'\n";
}

void handle_create_table(const std::string& input) {
    if (!validateDatabaseSelected()) return;

    auto parts = parseCommand(input);
    if (parts.name.empty()) {
        std::cout << "Syntax: CREATE TABLE <name> (col type, ...)\n";
        return;
    }

    auto open = parts.rest.find('(');
    auto close = parts.rest.find(')');

    if (open == std::string::npos || close == std::string::npos || close <= open) {
        std::cout << "Syntax error: missing or invalid column definition.\n";
        return;
    }

    std::string columnsStr = parts.rest.substr(open + 1, close - open - 1);
    auto columns = parseColumns(columnsStr);
    if (columns.empty()) return;

    Table table;
    table.name = parts.name;
    table.columns = std::move(columns);

    auto& db = databases[currentDatabase];
    if (db.contains(table.name)) {
        std::cout << "Table '" << table.name << "' already exists.\n";
        return;
    }

    db[table.name] = table;
    std::cout << "Created table '" << table.name << "' with " << table.columns.size() << " column(s).\n";
}

void save_current_database(const std::string& dbName, const std::string& path) {
    std::string targetDb = dbName.empty() ? currentDatabase : dbName;

    if (targetDb.empty()) {
        std::cout << "No database selected. Use: USE <name>\n";
        return;
    }

    if (!validateDatabaseExists(targetDb)) {
        return;
    }

    std::string filename = path.empty() ? (targetDb + ".txt") : path;
    std::ofstream file(filename);
    if (!file.is_open()) {
        std::cout << "Could not open file '" << filename << "' for writing.\n";
        return;
    }

    file << "DATABASE " << targetDb << "\n\n";

    const auto& db = databases[targetDb];
    for (const auto& [tableName, table] : db) {
        file << "TABLE " << tableName << "\n";

        for (const auto& col : table.columns) {
            file << col.name << " " << col.type;
            if (col.isPrimaryKey) file << " PRIMARY KEY";
            file << ",";
        }
        file << "\n";

        for (const auto& row : table.rows) {
            for (size_t i = 0; i < row.values.size(); ++i) {
                if (i > 0) file << ",";
                std::visit([&file](const auto& v) {
                    using T = std::decay_t<decltype(v)>;
                    if constexpr (std::is_same_v<T, bool>) {
                        file << (v ? "true" : "false");
                    } else {
                        file << v;
                    }
                }, row.values[i]);
            }
            file << "\n";
        }
        file << "\n";
    }

    std::cout << "Database '" << targetDb << "' saved to '" << filename << "'\n";
}

void handle_load_database(const std::string& input) {
    auto parts = parseCommand(input);

    if (parts.name.empty()) {
        std::cout << "Syntax: LOAD <database> [path]\n";
        return;
    }

    std::string filename = parts.rest.empty() ? (parts.name + ".txt") : parts.rest;
    std::ifstream in(filename);
    if (!in) {
        std::cout << "Could not open file '" << filename << "'\n";
        return;
    }

    std::string line;
    std::getline(in, line);
    if (line != "DATABASE " + parts.name) {
        std::cout << "File format error or wrong database file.\n";
        return;
    }

    std::map<std::string, Table> loadedDb;
    Table currentTable;

    while (std::getline(in, line)) {
        if (line.empty()) continue;

        if (line.starts_with("TABLE ")) {
            if (!currentTable.name.empty()) {
                loadedDb[currentTable.name] = currentTable;
                currentTable = Table{};
            }
            currentTable.name = line.substr(6);
        } else if (!currentTable.columns.size()) {
            std::istringstream colStream(line);
            std::string colDef;
            while (std::getline(colStream, colDef, ',')) {
                colDef.erase(0, colDef.find_first_not_of(" \t"));
                colDef.erase(colDef.find_last_not_of(" \t") + 1);

                std::istringstream defStream(colDef);
                std::string colName, colType, constraint;
                defStream >> colName >> colType;

                bool isPrimaryKey = false;
                while (defStream >> constraint) {
                    if (constraint == "PRIMARY" && defStream >> constraint && constraint == "KEY") {
                        isPrimaryKey = true;
                    }
                }

                if (colName.empty() || colType.empty()) {
                    std::cout << "Invalid column: '" << colDef << "'\n";
                    return;
                }

                if (!isValidColumnType(colType)) {
                    printInvalidTypeError(colType);
                    return;
                }

                currentTable.columns.push_back(Column(colName, colType, isPrimaryKey));
            }
        } else {
            Row row;
            std::istringstream rowStream(line);
            std::string rawVal;
            for (const auto& col : currentTable.columns) {
                std::getline(rowStream, rawVal, ',');
                rawVal.erase(0, rawVal.find_first_not_of(" \t"));
                rawVal.erase(rawVal.find_last_not_of(" \t") + 1);

                try {
                    if (col.type == "int") {
                        if (!isValidColumnType(col.type, rawVal)) return;
                        row.values.push_back(std::stoi(rawVal));
                    } else if (col.type == "boolean") {
                        std::transform(rawVal.begin(), rawVal.end(), rawVal.begin(), ::tolower);
                        if (!isValidColumnType(col.type, rawVal)) return;
                        row.values.push_back(rawVal == "true");
                    } else {
                        row.values.push_back(rawVal);
                    }
                } catch (const std::exception&) {
                    std::cout << "Invalid value for column '" << col.name << "'\n";
                    return;
                }
            }
            currentTable.rows.push_back(row);
        }
    }

    if (!currentTable.name.empty()) {
        loadedDb[currentTable.name] = currentTable;
    }

    databases[parts.name] = loadedDb;
    currentDatabase = parts.name;
    std::cout << "Loaded database '" << parts.name << "' with " << loadedDb.size() << " table(s).\n";
}

void handle_show_tables() {
    if (!validateDatabaseSelected()) return;

    const auto& db = databases[currentDatabase];
    if (db.empty()) {
        std::cout << "(no tables)\n";
        return;
    }

    std::cout << "Tables in '" << currentDatabase << "':\n";
    for (const auto& [name, _] : db) {
        std::cout << "- " << name << "\n";
    }
}

void handle_describe_table(const std::string& input) {
    auto parts = parseCommand(input);

    if (parts.name.empty()) {
        std::cout << "Syntax: DESCRIBE TABLE <name>\n";
        return;
    }

    if (!validateTableExists(parts.name)) return;

    const auto& table = databases[currentDatabase][parts.name];
    std::cout << "Table '" << parts.name << "':\n";
    for (const auto& col : table.columns) {
        std::cout << "- " << col.name << " (" << col.type << ")";
        if (col.isPrimaryKey) std::cout << " PRIMARY KEY";
        std::cout << "\n";
    }
}

void handle_drop_table(const std::string& input) {
    auto parts = parseCommand(input);

    if (!validateTableExists(parts.name)) return;

    databases[currentDatabase].erase(parts.name);
    std::cout << "Dropped table '" << parts.name << "'\n";
}

void handle_drop_database(const std::string& input) {
    auto parts = parseCommand(input);

    if (parts.name.empty()) {
        std::cout << "Syntax: DROP DATABASE <name>\n";
        return;
    }

    if (!validateDatabaseExists(parts.name)) return;

    databases.erase(parts.name);
    if (currentDatabase == parts.name) {
        currentDatabase.clear();
    }
    std::cout << "Dropped database '" << parts.name << "'\n";
}

void handle_delete_from(const std::string& input) {
    auto parts = parseCommand(input);

    if (!validateTableExists(parts.name)) return;

    auto& table = databases[currentDatabase][parts.name];
    size_t oldSize = table.rows.size();

    std::vector<Condition> conditions;
    if (!parts.rest.empty()) {
        conditions = parseWhereClause(parts.rest);
    }

    if (!conditions.empty()) {
        table.rows.erase(
            std::remove_if(table.rows.begin(), table.rows.end(),
                [&](const Row& row) {
                    return evaluateCondition(row, table.columns, conditions);
                }
            ),
            table.rows.end()
        );
    } else {
        table.rows.clear();
    }

    size_t deletedCount = oldSize - table.rows.size();
    std::cout << "Deleted " << deletedCount << " row(s) from '" << parts.name << "'\n";
}

void handle_insert_into(const std::string& input) {
    if (!validateDatabaseSelected()) return;

    auto parts = parseCommand(input);
    if (parts.name.empty()) {
        std::cout << "Syntax: INSERT INTO <table> VALUES (...)\n";
        return;
    }

    if (!validateTableExists(parts.name)) return;

    auto& table = databases[currentDatabase][parts.name];

    std::istringstream restStream(parts.rest);
    std::string valuesKeyword;
    restStream >> valuesKeyword;
    if (valuesKeyword != "VALUES") {
        std::cout << "Syntax: INSERT INTO <table> VALUES (...)\n";
        return;
    }

    auto valuesStart = parts.rest.find('(');
    auto valuesEnd = parts.rest.find(')');

    if (valuesStart == std::string::npos || valuesEnd == std::string::npos || valuesEnd <= valuesStart) {
        std::cout << "Syntax error: missing or invalid VALUES clause.\n";
        return;
    }

    std::string valuesStr = parts.rest.substr(valuesStart + 1, valuesEnd - valuesStart - 1);
    std::istringstream valStream(valuesStr);
    std::string rawVal;
    Row row;

    int primaryKeyIndex = -1;
    for (size_t i = 0; i < table.columns.size(); ++i) {
        if (table.columns[i].isPrimaryKey) {
            primaryKeyIndex = i;
            break;
        }
    }

    for (const auto& col : table.columns) {
        if (!std::getline(valStream, rawVal, ',')) {
            std::cout << "Not enough values provided.\n";
            return;
        }

        rawVal.erase(0, rawVal.find_first_not_of(" \t"));
        rawVal.erase(rawVal.find_last_not_of(" \t") + 1);

        try {
            if (col.type == "int") {
                if (!rawVal.empty() && rawVal.front() == '"' && rawVal.back() == '"') {
                    rawVal = rawVal.substr(1, rawVal.length() - 2);
                }
                if (!isValidColumnType(col.type, rawVal)) return;
                row.values.push_back(std::stoi(rawVal));
            } else if (col.type == "boolean") {
                std::transform(rawVal.begin(), rawVal.end(), rawVal.begin(), ::tolower);
                if (!isValidColumnType(col.type, rawVal)) return;
                row.values.push_back(rawVal == "true");
            } else {
                if (!rawVal.empty() && rawVal.front() == '"' && rawVal.back() == '"') {
                    rawVal = rawVal.substr(1, rawVal.length() - 2);
                }
                row.values.push_back(rawVal);
            }
        } catch (const std::exception&) {
            std::cout << "Invalid value for column '" << col.name << "'\n";
            return;
        }
    }

    if (std::getline(valStream, rawVal, ',')) {
        std::cout << "Too many values provided.\n";
        return;
    }

    if (primaryKeyIndex != -1) {
        for (const auto& existingRow : table.rows) {
            if (existingRow.values[primaryKeyIndex] == row.values[primaryKeyIndex]) {
                std::cout << "Primary key violation: value already exists\n";
                return;
            }
        }
    }

    table.rows.push_back(row);
    std::cout << "Inserted 1 row into '" << parts.name << "'\n";
}

void handle_select_all(const std::string& input) {
    auto parts = parseCommand(input);

    if (!validateTableExists(parts.name)) return;

    const auto& table = databases[currentDatabase][parts.name];
    if (table.rows.empty()) {
        std::cout << "(no rows)\n";
        return;
    }

    std::vector<Condition> conditions;
    if (!parts.rest.empty()) {
        conditions = parseWhereClause(parts.rest);
        if (conditions.empty()) {
            return;
        }
    }

    std::vector<std::string> selectedColumns;
    if (parts.subcommand == "*") {
        for (const auto& col : table.columns) {
            selectedColumns.push_back(col.name);
        }
    } else {
        std::istringstream colStream(parts.subcommand);
        std::string colName;
        while (std::getline(colStream, colName, ',')) {
            colName.erase(0, colName.find_first_not_of(" \t"));
            colName.erase(colName.find_last_not_of(" \t") + 1);

            bool found = false;
            for (const auto& col : table.columns) {
                if (col.name == colName) {
                    found = true;
                    break;
                }
            }
            if (!found) {
                std::cout << "Column '" << colName << "' does not exist\n";
                return;
            }
            selectedColumns.push_back(colName);
        }
    }

    for (const auto& colName : selectedColumns) {
        std::cout << colName << "\t";
    }
    std::cout << "\n";

    for (const auto& row : table.rows) {
        if (evaluateCondition(row, table.columns, conditions)) {
            for (const auto& colName : selectedColumns) {
                int colIndex = -1;
                for (size_t i = 0; i < table.columns.size(); ++i) {
                    if (table.columns[i].name == colName) {
                        colIndex = i;
                        break;
                    }
                }

                const auto& val = row.values[colIndex];
                std::visit([](const auto& v) {
                    using T = std::decay_t<decltype(v)>;
                    if constexpr (std::is_same_v<T, bool>) {
                        std::cout << (v ? "true" : "false") << "\t";
                    } else {
                        std::cout << v << "\t";
                    }
                }, val);
            }
            std::cout << "\n";
        }
    }
}

void handle_show_databases() {
    if (databases.empty()) {
        std::cout << "(no databases)\n";
        return;
    }

    std::cout << "Available databases:\n";
    for (const auto& [name, _] : databases) {
        if (name == currentDatabase) {
            std::cout << "- " << name << " (in use)\n";
        } else {
            std::cout << "- " << name << "\n";
        }
    }

    if (currentDatabase.empty()) {
        std::cout << "\nNo database is currently in use. Use: USE <database>\n";
    }
}

void handle_alter_table(const std::string& input) {
    if (!validateDatabaseSelected()) return;

    auto parts = parseCommand(input);
    if (parts.name.empty()) {
        std::cout << "Syntax: ALTER TABLE <table> <operation>\n";
        return;
    }

    if (!validateTableExists(parts.name)) return;

    auto& table = databases[currentDatabase][parts.name];
    std::istringstream restStream(parts.rest);
    std::string operation, column, type;
    restStream >> operation >> column;

    if (operation == "ADD" && column == "COLUMN") {
        restStream >> column >> type;
        if (column.empty() || type.empty()) {
            std::cout << "Syntax: ALTER TABLE <table> ADD COLUMN <name> <type> [PRIMARY KEY]\n";
            return;
        }

        if (!isValidColumnType(type)) {
            printInvalidTypeError(type);
            return;
        }

        for (const auto& col : table.columns) {
            if (col.name == column) {
                std::cout << "Column '" << column << "' already exists\n";
                return;
            }
        }

        bool isPrimaryKey = false;
        std::string constraint;
        while (restStream >> constraint) {
            if (constraint == "PRIMARY" && restStream >> constraint && constraint == "KEY") {
                isPrimaryKey = true;
            }
        }

        table.columns.push_back(Column(column, type, isPrimaryKey));

        for (auto& row : table.rows) {
            if (type == "int") {
                row.values.push_back(0);
            } else {
                row.values.push_back("");
            }
        }

        std::cout << "Added column '" << column << "' to table '" << parts.name << "'\n";
    } else if (operation == "DROP" && column == "COLUMN") {
        restStream >> column;
        if (column.empty()) {
            std::cout << "Syntax: ALTER TABLE <table> DROP COLUMN <name>\n";
            return;
        }

        int colIndex = -1;
        for (size_t i = 0; i < table.columns.size(); ++i) {
            if (table.columns[i].name == column) {
                colIndex = i;
                break;
            }
        }

        if (colIndex == -1) {
            std::cout << "Column '" << column << "' does not exist\n";
            return;
        }

        if (table.columns.size() == 1) {
            std::cout << "Cannot drop the last column of a table\n";
            return;
        }

        table.columns.erase(table.columns.begin() + colIndex);

        for (auto& row : table.rows) {
            row.values.erase(row.values.begin() + colIndex);
        }

        std::cout << "Dropped column '" << column << "' from table '" << parts.name << "'\n";
    } else if (operation == "MODIFY" && column == "COLUMN") {
        restStream >> column >> type;
        if (column.empty() || type.empty()) {
            std::cout << "Syntax: ALTER TABLE <table> MODIFY COLUMN <name> <type> [PRIMARY KEY]\n";
            return;
        }

        if (!isValidColumnType(type)) {
            printInvalidTypeError(type);
            return;
        }

        auto it = std::find_if(table.columns.begin(), table.columns.end(),
            [&](const Column& col) { return col.name == column; });

        if (it == table.columns.end()) {
            std::cout << "Column '" << column << "' does not exist\n";
            return;
        }

        bool isPrimaryKey = it->isPrimaryKey;
        std::string constraint;
        while (restStream >> constraint) {
            if (constraint == "PRIMARY" && restStream >> constraint && constraint == "KEY") {
                isPrimaryKey = true;
            }
        }

        it->type = type;
        it->isPrimaryKey = isPrimaryKey;

        std::cout << "Modified column '" << column << "' in table '" << parts.name << "'\n";
    } else {
        std::cout << "Invalid ALTER TABLE operation. Supported operations: ADD COLUMN, DROP COLUMN, MODIFY COLUMN\n";
    }
}

void handle_update(const std::string& input) {
    if (!validateDatabaseSelected()) return;

    auto parts = parseCommand(input);
    if (parts.name.empty() || parts.subcommand.empty()) {
        std::cout << "Syntax: UPDATE <table> SET <column> = <value> [WHERE <condition>]\n";
        return;
    }

    if (!validateTableExists(parts.name)) return;

    auto& table = databases[currentDatabase][parts.name];

    std::istringstream setStream(parts.subcommand);
    std::string column, equals, valueStr;
    setStream >> column >> equals;
    if (equals != "=") {
        std::cout << "Syntax error in SET clause. Expected: <column> = <value>\n";
        return;
    }
    std::getline(setStream, valueStr);
    size_t start = valueStr.find_first_not_of(" \t");
    if (start != std::string::npos) {
        valueStr = valueStr.substr(start);
    }

    int colIndex = -1;
    for (size_t i = 0; i < table.columns.size(); ++i) {
        if (table.columns[i].name == column) {
            colIndex = i;
            break;
        }
    }

    if (colIndex == -1) {
        std::cout << "Column '" << column << "' does not exist\n";
        return;
    }

    Value newValue;
    try {
        if (table.columns[colIndex].type == "int") {
            if (!valueStr.empty() && valueStr.front() == '"' && valueStr.back() == '"') {
                valueStr = valueStr.substr(1, valueStr.length() - 2);
            }
            if (!isValidColumnType(table.columns[colIndex].type, valueStr)) return;
            newValue = std::stoi(valueStr);
        } else if (table.columns[colIndex].type == "boolean") {
            std::transform(valueStr.begin(), valueStr.end(), valueStr.begin(), ::tolower);
            if (!isValidColumnType(table.columns[colIndex].type, valueStr)) return;
            newValue = (valueStr == "true");
        } else {
            if (!valueStr.empty() && valueStr.front() == '"' && valueStr.back() == '"') {
                valueStr = valueStr.substr(1, valueStr.length() - 2);
            }
            newValue = valueStr;
        }
    } catch (const std::exception&) {
        std::cout << "Invalid value for column '" << column << "'\n";
        return;
    }

    std::vector<Condition> conditions;
    if (!parts.rest.empty()) {
        conditions = parseWhereClause(parts.rest);
    }

    size_t updatedCount = 0;
    for (auto& row : table.rows) {
        bool matches = true;
        for (const auto& cond : conditions) {
            if (!evaluateCondition(row, table.columns, {cond})) {
                matches = false;
                break;
            }
        }

        if (matches) {
            if (table.columns[colIndex].isPrimaryKey) {
                for (const auto& otherRow : table.rows) {
                    if (&otherRow != &row && otherRow.values[colIndex] == newValue) {
                        std::cout << "Primary key violation: value already exists\n";
                        return;
                    }
                }
            }
            row.values[colIndex] = newValue;
            updatedCount++;
        }
    }

    std::cout << "Updated " << updatedCount << " row(s) in '" << parts.name << "'\n";
}

void handle_lu(const std::string& input) {
    auto parts = parseCommand(input);

    if (parts.name.empty()) {
        std::cout << "Syntax: LU <database>\n";
        return;
    }

    handle_load_database("LOAD " + parts.name);

    handle_use_database("USE " + parts.name);
}

void handle_help() {
    std::cout << "\n Available Commands:\n\n";

    std::cout << "Database Management:\n";
    std::cout << "  CREATE DATABASE <name>          - Create a new database\n";
    std::cout << "  USE <name>                      - Select a database to use\n";
    std::cout << "  DROP DATABASE <name>            - Delete a database\n";
    std::cout << "  SHOW DATABASES                  - List all databases\n";
    std::cout << "  SAVE [database] [path]          - Save current database to file\n";
    std::cout << "  LOAD <database> [path]                - Load database from file\n";
    std::cout << "  LU <database>                   - Load and use database in one command (doesn't support path))\n\n";

    std::cout << "Table Management:\n";
    std::cout << "  CREATE TABLE <name> (col type [PRIMARY KEY], ...)  - Create a new table\n";
    std::cout << "  DROP TABLE <name>              - Delete a table\n";
    std::cout << "  SHOW TABLES                    - List all tables in current database\n";
    std::cout << "  DESCRIBE TABLE <name>          - Show table structure\n\n";

    std::cout << "Data Manipulation:\n";
    std::cout << "  INSERT INTO <table> VALUES (...)  - Insert a new row\n";
    std::cout << "  SELECT * FROM <table> [WHERE <condition>]  - Query data\n";
    std::cout << "  SELECT <col1, col2, ...> FROM <table> [WHERE <condition>]  - Query specific columns\n";
    std::cout << "  UPDATE <table> SET <col> = <value> [WHERE <condition>]  - Modify data\n";
    std::cout << "  DELETE FROM <table> [WHERE <condition>]  - Remove rows\n\n";

    std::cout << "Table Modification:\n";
    std::cout << "  ALTER TABLE <table> ADD COLUMN <name> <type> [PRIMARY KEY]  - Add new column\n";
    std::cout << "  ALTER TABLE <table> DROP COLUMN <name>  - Remove column\n";
    std::cout << "  ALTER TABLE <table> MODIFY COLUMN <name> <type> [PRIMARY KEY]  - Change column\n\n";

    std::cout << "WHERE Clause Operators:\n";
    std::cout << "  =, !=, >, <, >=, <=           - Comparison operators\n";
    std::cout << "  AND, OR                       - Logical operators\n\n";

    std::cout << "Data Types:\n";
    std::cout << "  int                           - Integer numbers\n";
    std::cout << "  string                        - Text (use double quotes)\n";
    std::cout << "  boolean                       - true or false\n\n";


    std::cout << "Notes:\n";
    std::cout << "  - String values must use double quotes (\")\n";
    std::cout << "  - Boolean values are true or false (case insensitive)\n";
    std::cout << "  - Primary key values must be unique\n";
    std::cout << "  - A database must be selected before table operations\n";
    std::cout << "  - Syntax is case-sensitive, all queries must be UPPERCASE, if you are confused please use the EXAMPLES command\n";

    std::cout << "Other commands:\n";

    std::cout << "  - EXAMPLES\n";
    std::cout << "  - HELP\n";

}

void handle_examples() {
    std::cout << "\nExample Queries:\n\n";

    std::cout << "Database Management:\n";
    std::cout << "  CREATE DATABASE dbname\n";
    std::cout << "  USE dbname\n";
    std::cout << "  SAVE DBandFILEname\n";
    std::cout << "  LOAD DBandFILEname\n";
    std::cout << "  SAVE dbname ../file.txt\n";
    std::cout << "  LOAD dbname ../file.txt\n";
    std::cout << "  SHOW DATABASES\n\n";

    std::cout << "Table Management:\n";
    std::cout << "  CREATE TABLE users (id int PRIMARY KEY, name string, age int, active boolean)\n";
    std::cout << "  SHOW TABLES\n";
    std::cout << "  DESCRIBE TABLE users\n";
    std::cout << "  ALTER TABLE users ADD COLUMN email string\n";
    std::cout << "  ALTER TABLE users MODIFY COLUMN age int PRIMARY KEY\n";
    std::cout << "  ALTER TABLE users DROP COLUMN email\n\n";

    std::cout << "Data Manipulation:\n";
    std::cout << "  INSERT INTO users VALUES (1, \"John Doe\", 25, true)\n";
    std::cout << "  SELECT * FROM users\n";
    std::cout << "  SELECT name, age FROM users WHERE age > 20\n";
    std::cout << "  SELECT * FROM users WHERE name = \"John Doe\" AND age > 20\n";
    std::cout << "  UPDATE users SET age = 26 WHERE name = \"John Doe\"\n";
    std::cout << "  DELETE FROM users WHERE age < 18\n\n";

    std::cout << "WHERE Clause Examples:\n";
    std::cout << "  WHERE age = 25\n";
    std::cout << "  WHERE name != \"John\"\n";
    std::cout << "  WHERE age > 20 AND age < 30\n";
    std::cout << "  WHERE name = \"John\" OR name = \"Jane\"\n";
    std::cout << "  WHERE active = true\n\n";

    std::cout << "Notes:\n";
    std::cout << "  - String values must be in double quotes (\")\n";
    std::cout << "  - Boolean values are true or false (case insensitive)\n";
    std::cout << "  - Primary key values must be unique\n";
}
