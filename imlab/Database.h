//---------------------------------------------------------------------------
#ifndef IMLAB_DATABASE_H
#define IMLAB_DATABASE_H
//---------------------------------------------------------------------------
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>
#include "infra/Register.h"
#include "parser/AST.h"

//---------------------------------------------------------------------------
namespace imlab {
    //---------------------------------------------------------------------------
    class Table {
    public:
        parser::Table schema;
        std::vector<std::vector<Register> > rows;

        std::unordered_map<std::string, size_t> indexMap;
        std::unordered_map<std::string, size_t> columnMap;

        Table();
        explicit Table(parser::Table schema);

        /// Get the number of rows in the table
        [[nodiscard]] uint64_t size() const;

        /// Insert a row into the table
        void insertRow(const std::vector<Register> &row, bool useIndex = true);

        /// Get a row by its key string
        std::vector<Register> getRow(const std::string &key);
        /// Get a row by its key values
        std::vector<Register> getRow(const std::vector<Register>& keyValues);
        /// Get a row by its index
        std::vector<Register> getRow(size_t rowIndex);

        /// Build the key string from key values
        std::string makeKeyFromValues(const std::vector<Register>& keyValues) const;

        /// Build the key string from a row based on the primary key columns
        std::string buildKey(const std::vector<Register> &row);

        /// Reserve space for n rows
        void reserve(size_t n);
    };

    //---------------------------------------------------------------------------
    class Database {
    public:
        bool profilingEnabled = false;
        /// Tables
        std::unordered_map<std::string, Table> tables;

        Database();

        /// Create a table in the db
        void createTable(const parser::Table& table);

        /// Get a table
        Table &getTable(const std::string &tableName);

        /// Get a table
        const Table &getTable(const std::string &tableName) const;

        /// Check if a table exists
        bool hasTable(const std::string &tableName) const;

        /// Get the size of a table
        uint64_t getSize(const std::string& tableName) const;
    };

    //---------------------------------------------------------------------------
} // namespace imlab
//---------------------------------------------------------------------------
#endif //IMLAB_DATABASE_H
