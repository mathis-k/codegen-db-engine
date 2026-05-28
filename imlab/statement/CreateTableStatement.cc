//---------------------------------------------------------------------------
#include "imlab/statement/CreateTableStatement.h"
#include "imlab/Database.h"
#include <mutex>
//---------------------------------------------------------------------------
using namespace std;
//---------------------------------------------------------------------------
namespace imlab::statement {
//---------------------------------------------------------------------------
CreateTableStatement::CreateTableStatement(imlab::parser::Table table) : Statement(Statement::Type::CreateTableStatementType), table(std::move(table)) {}
//---------------------------------------------------------------------------
void CreateTableStatement::run(Database& db) {
    db.createTable(getTable());
}
//---------------------------------------------------------------------------
} // namespace imlab::statement
//---------------------------------------------------------------------------