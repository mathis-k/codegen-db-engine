//---------------------------------------------------------------------------
#ifndef IMLAB_STATEMENT_COPYTABLESTATEMENT_H
#define IMLAB_STATEMENT_COPYTABLESTATEMENT_H
//---------------------------------------------------------------------------
#include "imlab/statement/Statement.h"
//---------------------------------------------------------------------------
namespace imlab {
//---------------------------------------------------------------------------
namespace statement {
//---------------------------------------------------------------------------
class CopyTableStatement : public Statement {
    public:
    CopyTableStatement(std::string table, std::string file, std::string delimiter);
    ~CopyTableStatement() override = default;

    void run(Database& db) override;

    std::string_view getTable() const { return table; }
    std::string_view getFile() const { return file; }
    std::string_view getDelimiter() const { return delimiter; }

    void optimize(imlab::OptimizerPass pass) override {}

    private:
    std::string table;
    std::string file;
    std::string delimiter;
};
//---------------------------------------------------------------------------
} // namespace statement
} // namespace imlab
//---------------------------------------------------------------------------
#endif //IMLAB_STATEMENT_COPYTABLESTATEMENT_H
//---------------------------------------------------------------------------
