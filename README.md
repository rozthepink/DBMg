# Database Management System (DBMg)

A lightweight, command-line based database management system written in C++. This project implements a simple but functional database system that supports basic SQL-like operations. However it is not fully implemented, so expect a few (a lot actually) bugs here and there.

### Known limitations

This was a learning project, and some edge cases are not handled: parsing of quoted strings with spaces, type validation on INSERT, and error recovery after malformed commands. If I continued it, I'd add a proper tokenizer and unit tests.

## Features

- Create and manage multiple databases
- Create, alter, and drop tables
- Insert, update, and delete records
- Select data with basic querying capabilities
- Save and load databases
- Command-line interface with interactive commands

## Supported Commands

- `CREATE DATABASE <name>` - Create a new database
- `USE <database>` - Switch to a specific database
- `CREATE TABLE <name> (<columns>)` - Create a new table
- `DROP TABLE <name>` - Delete a table
- `DROP DATABASE <name>` - Delete a database
- `INSERT INTO <table> VALUES (<values>)` - Insert new records
- `SELECT * FROM <table>` - Query data from a table
- `UPDATE <table> SET <values> WHERE <condition>` - Update existing records
- `DELETE FROM <table> WHERE <condition>` - Delete records
- `ALTER TABLE <table> <operation>` - Modify table structure
- `SHOW TABLES` - List all tables in current database
- `SHOW DATABASES` - List all databases
- `DESCRIBE <table>` - Show table structure
- `SAVE` - Save current database
- `LOAD <database>` - Load a database
- `HELP` - Show available commands
- `EXAMPLES` - Show usage examples
- `EXIT` - Exit the program

## Building the Project

### Prerequisites

- CMake (version 3.10 or higher)
- C++ compiler with C++17 support

### Build Instructions

1. Clone the repository:
```bash
git clone https://github.com/rozthepink/DBMg.git
cd DBMg
```

2. Create a build directory and build the project:
```bash
mkdir build
cd build
cmake ..
cmake --build .
```

3. Run the program:
```bash
./DBMg
```

## Data Types

The system supports the following data types:
- Integer
- String
- Float
- Boolean

## Project Structure

- `main.cpp` - Main program entry point and command processing
- `database.h/cpp` - Core database functionality and data structures
- `commands.h/cpp` - Command parsing and handling
- `CMakeLists.txt` - Build configuration

## License

This project is licensed under the NOT FOR USE License - see the LICENSE file for details. 
