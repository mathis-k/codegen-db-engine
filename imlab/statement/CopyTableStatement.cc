//---------------------------------------------------------------------------
#include "imlab/statement/CopyTableStatement.h"

#include <fstream>
#include <imlab/runtime/RuntimeException.h>
//---------------------------------------------------------------------------
using namespace std;
//---------------------------------------------------------------------------
namespace imlab::statement {
//---------------------------------------------------------------------------
CopyTableStatement::CopyTableStatement(string table, string file, string delimiter) : Statement(Statement::Type::CopyTableStatementType), table(std::move(table)), file(std::move(file)), delimiter(std::move(delimiter)) {}
//---------------------------------------------------------------------------
void CopyTableStatement::run(Database& db) {
    // to do so, open the file, read the data line by line, split the line at its delimiters,
    // and call the corresponding castString function of the type (for this you can hardcode
    // a huge switch statement for the required datatypes of the tpcc scheme for now)
    auto Split = [](const std::string &line, char delim) {
        std::vector<std::string> tokens;
        std::stringstream ss(line);
        std::string token;
        while (std::getline(ss, token, delim)) tokens.push_back(token);
        return tokens;
    };

    auto &tbl = db.getTable(table);

    std::ifstream infile(file);
    if (!infile.is_open()) {
        throw imlab::RuntimeException("Could not open file " + file);
    }

    std::string line;
    while (std::getline(infile, line)) {
        auto t = Split(line, delimiter[0]);
        if (t.size() != tbl.schema.columns.size()) {
            throw RuntimeException("Column count mismatch in COPY");
        }

        std::vector<Register> row;
        row.reserve(tbl.schema.columns.size());


        for (const auto &[id, type]: tbl.schema.columns) {
            const std::string &val = t.at(row.size());

            switch (type.getClass()) {
                case imlab::Type::kInteger:
                    row.emplace_back(Register::from(Integer::input(val, type)));
                    break;
                case imlab::Type::kNumeric:
                    row.emplace_back(Register::from(Numeric::input(val, type), type));
                    break;
                case imlab::Type::kText:
                case imlab::Type::kChar:
                case imlab::Type::kVarchar:
                    row.emplace_back(Register::from(Text::input(val, type), type));
                    break;
                case imlab::Type::kTimestamp:
                    row.emplace_back(Register::from(Timestamp::input(val, type)));
                    break;
                case imlab::Type::kBool:
                    row.emplace_back(Register::from(Bool::input(val, type)));
                    break;
                default:
                    throw RuntimeException("Unsupported type in COPY");
            }
        }
        tbl.insertRow(row);
    }
    infile.close();
}
//---------------------------------------------------------------------------
} // namespace imlab::statement
//---------------------------------------------------------------------------
