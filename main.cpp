#include <iostream>
#include <string>
#include "commands.h"
#include "database.h"

extern std::string currentDatabase;
extern std::map<std::string, std::map<std::string, Table>> databases;

int main() {
    std::string line;

    std::cout << "Database Manager started. Type EXIT to quit, type HELP for help.\n";

    while (true) {
        std::cout << "> ";
        if (!std::getline(std::cin, line)) break;

        if (line == "EXIT") {
            for (const auto& [dbName, _] : databases) {
                save_current_database(dbName);
            }
            break;
        }

        auto parts = parseCommand(line);

        if (parts.command == "CREATE" && parts.subcommand == "DATABASE") {
            handle_create_database(line);
        } else if (parts.command == "USE") {
            handle_use_database(line);
        } else if (parts.command == "CREATE" && parts.subcommand == "TABLE") {
            handle_create_table(line);
        } else if (parts.command == "LOAD") {
            handle_load_database(line);
        } else if (parts.command == "INSERT") {
            handle_insert_into(line);
        } else if (line == "SHOW TABLES") {
            handle_show_tables();
        } else if (parts.command == "DESCRIBE") {
            handle_describe_table(line);
        } else if (parts.command == "DROP" && parts.subcommand == "TABLE") {
            handle_drop_table(line);
        } else if (parts.command == "DROP" && parts.subcommand == "DATABASE") {
            handle_drop_database(line);
        } else if (parts.command == "DELETE") {
            handle_delete_from(line);
        } else if (parts.command == "SELECT") {
            handle_select_all(line);
        } else if (parts.command == "SAVE") {
            save_current_database(parts.name, parts.rest);
        } else if (line == "SHOW DATABASES") {
            handle_show_databases();
        } else if (parts.command == "ALTER") {
            handle_alter_table(line);
        } else if (parts.command == "UPDATE") {
            handle_update(line);
        } else if (parts.command == "LU") {
            handle_lu(line);
        } else if (parts.command == "HELP" || parts.command == "help" || parts.command == "?") {
            handle_help();
        } else if (parts.command == "EXAMPLES" || parts.command == "examples") {
            handle_examples();
        } else {
            std::cout << "Unknown command: " << line << "\n";
        }
    }

    std::cout << "Goodbye.\n";
    return 0;
}
