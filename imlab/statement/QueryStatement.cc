//---------------------------------------------------------------------------
#include "imlab/statement/QueryStatement.h"
#include "imlab/algebra/Operator.h"
#include "imlab/runtime/RuntimeException.h"
#include "imlab/statement/Statement.h"
#include "imlab/infra/Helper.h"

#include <fstream>
#include <sstream>
#include <iostream>
#include <cstdlib>
#include <dlfcn.h>
#include <filesystem>
#include <fmt/core.h>
#include <chrono>
#include <ctime>
#include <iomanip>
//---------------------------------------------------------------------------
using namespace std;

//---------------------------------------------------------------------------
namespace imlab::statement {
    namespace {
        void appendGeneratedQueryLog(const std::filesystem::path &repoRoot,
                                     size_t queryId,
                                     const std::string &srcFile,
                                     const std::string &soFile,
                                     const std::string &sql) {
            const auto logDir = repoRoot / "logs";
            std::filesystem::create_directories(logDir);
            const auto logFile = logDir / "generated_queries.log";

            std::ofstream out(logFile, std::ios::app);
            if (!out.is_open()) {
                throw RuntimeException(fmt::format("Failed to open generated query log file: {}", logFile.string()));
            }

            const auto now = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
            out << "=== Generated Query " << queryId << " ===\n";
            out << "timestamp: " << std::put_time(std::localtime(&now), "%Y-%m-%d %H:%M:%S") << "\n";
            out << "source: " << srcFile << "\n";
            out << "shared_object: " << soFile << "\n";
            out << "sql:\n" << sql << "\n";
            out << "\n";
        }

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
            throw RuntimeException("Could not locate repository root (missing CMakeLists.txt in parent chain)");
        }

        std::filesystem::path resolveBuildDir(const std::filesystem::path &cwd,
                                              const std::filesystem::path &repoRoot) {
            if (std::filesystem::exists(cwd / "libimlab.so")) {
                return cwd;
            }
            const auto releaseDir = repoRoot / "cmake-build-release";
            if (std::filesystem::exists(releaseDir / "libimlab.so")) {
                return releaseDir;
            }
            throw RuntimeException("Could not find libimlab.so. Build `imlab` first.");
        }

        std::string resolveCxxCompiler() {
            if (const char *envCxx = std::getenv("CXX"); envCxx && *envCxx) {
                return envCxx;
            }
            return "c++";
        }
    } // namespace

    //---------------------------------------------------------------------------
    QueryStatement::QueryStatement(unique_ptr<algebra::Operator> tree) : Statement(Statement::Type::QueryStatementType),
                                                                         tree(std::move(tree)) {
    }

    //---------------------------------------------------------------------------
    QueryStatement::~QueryStatement() = default;

    //---------------------------------------------------------------------------
    void QueryStatement::run(Database &db) {
        static size_t query_counter = 0;
        const size_t query_id = ++query_counter;
        helper::NameGeneratorContext ctx("q" + std::to_string(query_id) + "_");

        //-------------------------------------------------------------------------
        const auto cwd = std::filesystem::current_path();
        const auto project_root = findRepoRoot(cwd);
        const auto build_dir = resolveBuildDir(cwd, project_root);
        std::filesystem::path codegen_dir = project_root / "codegen";
        std::filesystem::path queries_dir = codegen_dir / "queries";

        std::filesystem::create_directories(queries_dir);

        const std::string base = fmt::format("query_{}", query_id);
        const std::string src_file = (queries_dir / (base + ".cc")).string();
        const std::string so_file = (queries_dir / (base + ".so")).string();

        appendGeneratedQueryLog(project_root, query_id, src_file, so_file, getSQL());

        //-------------------------------------------------------------------------
        auto codegen_start = std::chrono::high_resolution_clock::now();

        std::ostringstream code;
        code << "#include <iostream>\n";
        code << "#include <tbb/parallel_for.h>\n";
        code << "#include <tbb/blocked_range.h>\n";
        code << "#include <tbb/enumerable_thread_specific.h>\n";
        code << "#include \"imlab/Database.h\"\n";
        code << "#include \"imlab/infra/Register.h\"\n";
        code << "#include \"imlab/infra/HashTable.h\"\n";
        code << "#include \"imlab/infra/Hash.h\"\n";
        code << "using namespace imlab;\n\n";
        code << "extern \"C\" void runQuery(Database& db, std::ostream& out) {\n";

        tree->prepare({}, nullptr);
        tree->produce(code);

        code << "}\n";

        auto codegen_end = std::chrono::high_resolution_clock::now();
        std::chrono::duration<double, std::milli> codegen_time = codegen_end - codegen_start;

        {
            std::ofstream out(src_file);
            if (!out.is_open()) {
                throw RuntimeException(fmt::format("Failed to open temporary source file: {}", src_file));
            }
            out << code.str();
        }

        //-----------------------------------------------------------------------
        auto compile_start = std::chrono::high_resolution_clock::now();

        const std::string compile_cmd = fmt::format(
            "{0} -std=c++23 -O2 -fPIC -shared "
            "-I{1} {4} -o {3} "
            "-L{2} {2}/libimlab.so -ltbb "
            "-Wl,-rpath,{2} -Wl,--as-needed",
            resolveCxxCompiler(),
            project_root.string(),
            build_dir.string(),
            so_file,
            src_file
        );

        if (int ret = std::system(compile_cmd.c_str()); ret != 0) {
            throw RuntimeException(fmt::format("Query code compilation failed (exit code {}):\n", ret));
        }

        auto compile_end = std::chrono::high_resolution_clock::now();
        std::chrono::duration<double, std::milli> compile_time = compile_end - compile_start;

        //-----------------------------------------------------------------------
        void *handle = dlopen(so_file.c_str(), RTLD_LAZY);
        if (!handle) {
            throw RuntimeException(fmt::format("dlopen() failed: {}", dlerror()));
        }

        using RunQueryFn = void (*)(Database &, std::ostream &);
        auto fn = reinterpret_cast<RunQueryFn>(dlsym(handle, "runQuery"));
        if (!fn) {
            dlclose(handle);
            throw RuntimeException(fmt::format("dlsym(runQuery) failed: {}", dlerror()));
        }

        //-----------------------------------------------------------------------
        auto exec_start = std::chrono::high_resolution_clock::now();

        try {
            fn(db, std::cout);
        } catch (const std::exception &e) {
            dlclose(handle);
            throw RuntimeException(fmt::format("Error while executing query: {}", e.what()));
        }

        auto exec_end = std::chrono::high_resolution_clock::now();
        std::chrono::duration<double, std::milli> exec_time = exec_end - exec_start;

        //-----------------------------------------------------------------------
        dlclose(handle);
        std::filesystem::remove(so_file);

        //-----------------------------------------------------------------------
        std::chrono::duration<double, std::milli> overall_time = codegen_time + compile_time + exec_time;

        if (db.profilingEnabled) {
            std::cout << fmt::format(
                "\n⏱  Codegen: {:.2f} ms | Compile: {:.2f} ms | Execute: {:.2f} ms | Total: {:.2f} ms\n",
                codegen_time.count(),
                compile_time.count(),
                exec_time.count(),
                overall_time.count());
        }
    }

    //---------------------------------------------------------------------------
    void QueryStatement::optimize(imlab::OptimizerPass pass) {
        tree->optimize(tree, pass);
    }

    //---------------------------------------------------------------------------
} // namespace imlab::statement
//---------------------------------------------------------------------------
