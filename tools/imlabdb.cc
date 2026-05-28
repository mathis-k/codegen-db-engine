// ---------------------------------------------------------------------------
// IMLAB
// ---------------------------------------------------------------------------

#include <chrono>

#include "imlab/Database.h"
#include "imlab/parser/ParseContext.h"
#include "imlab/semana/SemanticAnalysis.h"
#include <imlab/statement/Statement.h>

#include "statictpcc/TPCC.h"

#include <iostream>
#include <ranges>
#include <sstream>
#include <fstream>
#include <filesystem>
#include <deque>

using namespace imlab;

int main() {
    std::ios::sync_with_stdio(false);
    std::cerr.rdbuf(std::cout.rdbuf());

    // Find and clean up generated query directories at startup
    auto findRepoRoot = [](std::filesystem::path start) {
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
    };

    const auto repoRoot = findRepoRoot(std::filesystem::current_path());
    if (!repoRoot.empty()) {
        // Clean up generated query files (keep queries/ directory but remove .cc and .so files)
        const auto queriesDir = repoRoot / "codegen" / "queries";
        if (std::filesystem::exists(queriesDir)) {
            for (const auto &entry: std::filesystem::directory_iterator(queriesDir)) {
                if (entry.is_regular_file() &&
                    (entry.path().extension() == ".cc" || entry.path().extension() == ".so")) {
                    std::filesystem::remove(entry.path());
                }
            }
        }

        // Reset/truncate the generated queries log
        const auto logPath = repoRoot / "logs" / "generated_queries.log";
        std::ofstream logFile(logPath, std::ios::trunc);
        if (logFile.is_open()) {
            logFile.close();
        }
    }

    Database db;
    db.profilingEnabled = true;
    parser::ParseContext parse_context;
    semana::SemanticAnalysis semantic_analysis;

    std::string query, line;

    std::cout << "Type .help for commands or any SQL statement ending with ';'\n";

    while (true) {
        std::cout << "mathiSQL> " << std::flush;

        query.clear();
        bool handledMetaCommand = false;
        while (std::getline(std::cin, line)) {
            if (!line.empty() && line[0] == '.') {
                std::istringstream meta(line);
                std::string cmd;
                meta >> cmd;

                if (cmd == ".help") {
                    std::cout << "Available commands:\n"
                            "  .help                Show this help message\n"
                            "  .tpcc                Load TPC-C dataset\n"
                            "  .tables              List all tables\n"
                            "  .schema  <table>     Show table schema\n"
                            "  .count   <table>     Show row count of a table\n"
                            "  .logs [n]            Show last n generated-query log entries (default: 5)\n"
                            "  .exit                Exit shell\n";
                } else if (cmd == ".logs") {
                    size_t limit = 5;
                    if (std::string arg; meta >> arg) {
                        try {
                            limit = std::stoull(arg);
                        } catch (...) {
                            std::cout << "Usage: .logs [n]\n";
                            handledMetaCommand = true;
                            break;
                        }
                    }

                    if (limit == 0) {
                        std::cout << "(requested 0 entries)\n";
                        handledMetaCommand = true;
                        break;
                    }

                    auto findRepoRoot = [](std::filesystem::path start) {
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
                    };

                    const auto repoRoot = findRepoRoot(std::filesystem::current_path());
                    if (repoRoot.empty()) {
                        std::cout << "Could not locate repository root.\n";
                        handledMetaCommand = true;
                        break;
                    }

                    const auto logPath = repoRoot / "logs" / "generated_queries.log";
                    std::ifstream in(logPath);
                    if (!in.is_open()) {
                        std::cout << "No query log found at: " << logPath << "\n";
                        handledMetaCommand = true;
                        break;
                    }

                    std::deque<std::string> entries;
                    std::string line;
                    std::ostringstream current;
                    bool inEntry = false;

                    while (std::getline(in, line)) {
                        if (line.rfind("=== Generated Query ", 0) == 0) {
                            if (inEntry) {
                                entries.push_back(current.str());
                                if (entries.size() > limit) {
                                    entries.pop_front();
                                }
                                current.str("");
                                current.clear();
                            }
                            inEntry = true;
                        }
                        if (inEntry) {
                            current << line << '\n';
                        }
                    }

                    if (inEntry) {
                        entries.push_back(current.str());
                        if (entries.size() > limit) {
                            entries.pop_front();
                        }
                    }

                    if (entries.empty()) {
                        std::cout << "(no generated query entries)\n";
                    } else {
                        for (const auto &entry: entries) {
                            std::cout << entry;
                        }
                    }
                } else if (cmd == ".tpcc") {
                    auto start = std::chrono::high_resolution_clock::now();
                    statictpcc::TPCC::LoadTPCC(db, "../data/tpcc");
                    auto end = std::chrono::high_resolution_clock::now();
                    std::chrono::duration<double, std::milli> elapsed = end - start;
                    std::cout << "✅ Loaded TPC-C dataset in " << elapsed.count() << " ms\n";
                } else if (cmd == ".tables") {
                    if (db.tables.empty()) {
                        std::cout << "(no tables)\n";
                    } else {
                        for (const auto &[name, _]: db.tables) {
                            std::cout << name << "\n";
                        }
                    }
                } else if (cmd == ".schema") {
                    std::string table;
                    meta >> table;
                    if (table.empty()) {
                        std::cout << "Usage: .schema <table>\n";
                    } else if (!db.hasTable(table)) {
                        std::cout << "Table '" << table << "' not found.\n";
                    } else {
                        auto &t = db.getTable(table);
                        std::cout << t.schema.id << " (\n";
                        for (size_t i = 0; i < t.schema.columns.size(); i++) {
                            const auto &col = t.schema.columns[i];
                            std::cout << "  " << col.id << " " << col.type.toString();
                            if (i + 1 < t.schema.columns.size()) std::cout << ",";
                            std::cout << "\n";
                        }
                        std::cout << ");\n";
                    }
                } else if (cmd == ".count") {
                    std::string table;
                    meta >> table;
                    if (table.empty()) {
                        if (db.tables.empty()) {
                            std::cout << "(no tables)\n";
                        } else {
                            for (const auto &key: db.tables | std::views::keys) {
                                std::cout << key << ": " << db.getTable(key).size() << " rows\n";
                            }
                        }
                    } else if (!db.hasTable(table)) {
                        std::cout << "Table '" << table << "' not found.\n";
                    } else {
                        std::cout << db.getTable(table).size() << " rows\n";
                    }
                } else if (cmd == ".exit" || cmd == ".quit") {
                    return 0;
                } else {
                    std::cout << "Unknown command. Type .help for help.\n";
                }
                handledMetaCommand = true;
                break;
            }

            if (line.empty()) {
                std::cout << "     > " << std::flush;
                continue;
            }
            query += line + "\n";
            if (line.find(';') != std::string::npos) break;
            std::cout << "     > " << std::flush;
        }

        if (handledMetaCommand) {
            continue;
        }

        if (query.empty()) {
            continue;
        }

        try {
            std::istringstream iss(query);
            auto parseTrees = parse_context.Parse(iss);

            for (auto &ast_ptr: parseTrees) {
                const auto statement = semantic_analysis.buildStatement(*ast_ptr, db);
                statement->setSQL(query);
                statement->optimize(OptimizerPass::PredicatePushdown);
                statement->run(db);
            }
        } catch (const std::exception &e) {
            std::cerr << "❌ Error: " << e.what() << "\n";
        }
    }
    return 0;
}
