#pragma once
#include <string>
#include <map>
#include <vector>
#include <variant>
#include <memory>
#include <stdexcept>

class DatabaseError : public std::runtime_error {
public:
    explicit DatabaseError(const std::string& message) : std::runtime_error(message) {}
};

using Value = std::variant<int, std::string, float, bool>;

struct Column {
    std::string name;
    std::string type;
    bool isPrimaryKey;

    Column(const std::string& n, const std::string& t, bool pk = false)
        : name(n), type(t), isPrimaryKey(pk) {}
};

struct Row {
    std::vector<Value> values;
};

struct Table {
    std::string name;
    std::vector<Column> columns;
    std::vector<Row> rows;
};

class Database {
private:
    std::map<std::string, std::map<std::string, Table>> databases;
    std::string currentDatabase;

public:
    void createDatabase(const std::string& name);
    void useDatabase(const std::string& name);
    void dropDatabase(const std::string& name);
    void saveDatabase() const;
    void loadDatabase(const std::string& name);

    void createTable(const std::string& name, const std::vector<Column>& columns);
    void dropTable(const std::string& name);
    void showTables() const;
    void describeTable(const std::string& name) const;

    void insertInto(const std::string& tableName, const std::vector<Value>& values);
    void deleteFrom(const std::string& tableName, const std::string& condition);
    void selectFrom(const std::string& tableName, const std::string& condition = "") const;

    bool hasDatabase(const std::string& name) const;
    bool hasTable(const std::string& name) const;
    std::string getCurrentDatabase() const { return currentDatabase; }
};
