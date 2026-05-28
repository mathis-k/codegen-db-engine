//---------------------------------------------------------------------------
#include "imlab/Database.h"
#include <cctype>
#include <filesystem>

//---------------------------------------------------------------------------
namespace imlab {
    namespace {
        std::string normalizeTableName(const std::string &name) {
            std::string key = name;
            std::ranges::transform(key, key.begin(), [](unsigned char c) {
                return static_cast<char>(std::tolower(c));
            });
            return key;
        }

        /// Find the repository root by looking for CMakeLists.txt
        std::filesystem::path findRepoRoot(std::filesystem::path start) {
            while (!start.empty()) {
                if (std::filesystem::exists(start / "CMakeLists.txt")) {
                    return start;
                }
                const auto parent = start.parent_path();
                if (parent == start) {
                    break;
                }
                start = parent;
            }
            return std::filesystem::path{};
        }

        /// Flush (clear) the logs and queries directories
        void flushLogsAndQueries(const std::filesystem::path &repoRoot) {
            if (repoRoot.empty()) {
                return;  // If repo root not found, skip flushing
            }

            const auto logsDir = repoRoot / "logs";
            const auto queriesDir = repoRoot / "codegen" / "queries";

            // Remove and recreate logs directory
            if (std::filesystem::exists(logsDir)) {
                std::filesystem::remove_all(logsDir);
            }
            std::filesystem::create_directories(logsDir);

            // Remove and recreate queries directory
            if (std::filesystem::exists(queriesDir)) {
                std::filesystem::remove_all(queriesDir);
            }
            std::filesystem::create_directories(queriesDir);
        }
    } // namespace

    //---------------------------------------------------------------------------
    Database::Database() {
        const auto repoRoot = findRepoRoot(std::filesystem::current_path());
        flushLogsAndQueries(repoRoot);
    }

    //---------------------------------------------------------------------------
    Table::Table() = default;
    Table::Table(parser::Table schema) : schema(std::move(schema)) {
        for (size_t i = 0; i < this->schema.columns.size(); ++i) {
            columnMap[this->schema.columns[i].id] = i;
        }
    }

    //---------------------------------------------------------------------------
    uint64_t Table::size() const {
        return rows.size();
    }

    //---------------------------------------------------------------------------
    void Table::reserve(const size_t n) {
        rows.reserve(n);
    }

    //---------------------------------------------------------------------------
    void Table::insertRow(const std::vector<Register> &row, bool useIndex) {
        if (useIndex) {
            const std::string key = buildKey(row);
            if (indexMap.contains(key) && !key.empty()) {
                throw std::runtime_error("Duplicate primary key insertion");
            }
            indexMap[key] = rows.size();
        }
        rows.emplace_back(row);
    }

    //---------------------------------------------------------------------------
    std::vector<Register> Table::getRow(const std::string &key) {
        if (!indexMap.contains(key)) {
            throw std::runtime_error("Key not found");
        }
        const size_t rowIndex = indexMap[key];
        return rows[rowIndex];
    }

    std::vector<Register> Table::getRow(const std::vector<Register> &keyValues) {
        const std::string key = makeKeyFromValues(keyValues);
        return getRow(key);
    }

    std::vector<Register> Table::getRow(const size_t rowIndex) {
        return rows[rowIndex];
    }

    //---------------------------------------------------------------------------
    std::string Table::makeKeyFromValues(const std::vector<Register> &keyValues) const {
        if (keyValues.size() != schema.primary_key.size()) {
            throw std::runtime_error("Key values size does not match primary key size");
        }
        std::string key;
        for (const auto &val: keyValues) {
            key += std::to_string(val.get_hash()) + "|";
        }
        return key;
    }

    //---------------------------------------------------------------------------
    std::string Table::buildKey(const std::vector<Register> &row) {
        std::string key;
        key.reserve(schema.primary_key.size() * 16);
        for (const auto &[colName, colType]: schema.primary_key) {
            const size_t colIndex = columnMap[colName];
            const Register &val = row[colIndex];
            key += std::to_string(val.get_hash()) + "|";
        }
        return key;
    }

    //---------------------------------------------------------------------------
    void Database::createTable(const parser::Table &table) {
        const std::string key = normalizeTableName(table.id);

        if (tables.contains(key)) {
            throw std::runtime_error("Table already exists: " + key);
        }

        tables.emplace(key, Table(table));
    }

    //---------------------------------------------------------------------------
    Table &Database::getTable(const std::string &tableName) {
        const std::string key = normalizeTableName(tableName);
        return tables.at(key);
    }

    //---------------------------------------------------------------------------
    const Table &Database::getTable(const std::string &tableName) const {
        const std::string key = normalizeTableName(tableName);
        return tables.at(key);
    }

    //---------------------------------------------------------------------------
    bool Database::hasTable(const std::string &tableName) const {
        const std::string key = normalizeTableName(tableName);
        return tables.contains(key);
    }

    //---------------------------------------------------------------------------
    uint64_t Database::getSize(const std::string& tableName) const {
        return tables.at(normalizeTableName(tableName)).rows.size();
    }
} // namespace imlab
//---------------------------------------------------------------------------
