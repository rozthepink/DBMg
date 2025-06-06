#pragma once
#include <string>
#include "database.h"

struct CommandParts {
    std::string command;
    std::string subcommand;
    std::string name;
    std::string rest;
};

void handle_create_database(const std::string& input);
void handle_use_database(const std::string& input);
void handle_create_table(const std::string& input);
void handle_show_tables();
void handle_describe_table(const std::string& input);
void handle_drop_table(const std::string& input);
void handle_drop_database(const std::string& input);
void handle_insert_into(const std::string& input);
void handle_select_all(const std::string& input);
void handle_delete_from(const std::string& input);
void handle_load_database(const std::string& input);
void handle_lu(const std::string& input);
void handle_show_databases();
void save_current_database(const std::string& dbName, const std::string& path = "");
void handle_alter_table(const std::string& input);
void handle_update(const std::string& input);
void handle_help();
void handle_examples();

CommandParts parseCommand(const std::string& input);

