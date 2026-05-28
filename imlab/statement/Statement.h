//---------------------------------------------------------------------------
#ifndef IMLAB_STATEMENT_STATEMENT_H
#define IMLAB_STATEMENT_STATEMENT_H
//---------------------------------------------------------------------------
#include "imlab/Database.h"
#include "imlab/optimizer/OptimizerPass.h"
//---------------------------------------------------------------------------
namespace imlab::statement {
//---------------------------------------------------------------------------
class Statement {
    public:
    enum class Type : uint8_t {
        CreateTableStatementType,
        CopyTableStatementType,
        QueryStatementType,
    };

    explicit Statement(Type type) : type(type) {}
    virtual ~Statement() = default;

    Type getType() const { return type; }

    std::string getSQL() const {
        auto trim = [](const std::string &str) {
            size_t start = str.find_first_not_of(" \t\n\r");
            size_t end = str.find_last_not_of(" \t\n\r");
            return (start == std::string::npos) ? "" : str.substr(start, end - start + 1);
        };
        return trim(sql_);
    }
    void setSQL(const std::string& sql) { sql_ = sql; }

    virtual void run(Database& db) = 0;

    virtual void optimize(imlab::OptimizerPass pass) = 0;

    private:
    Type type;
    std::string sql_;
};
//---------------------------------------------------------------------------
} // namespace imlab::statement
//---------------------------------------------------------------------------
#endif //IMLAB_STATEMENT_STATEMENT_H
//---------------------------------------------------------------------------
