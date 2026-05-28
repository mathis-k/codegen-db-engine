// ---------------------------------------------------------------------------
// IMLAB
// ---------------------------------------------------------------------------
#include "gtest/gtest.h"
#include "imlab/Database.h"
#include "imlab/algebra/InnerJoin.h"
#include "imlab/algebra/Operator.h"
#include "imlab/algebra/Print.h"
#include "imlab/algebra/Select.h"
#include "imlab/parser/ParseContext.h"
#include "imlab/runtime/RuntimeException.h"
#include "imlab/semana/SemanticAnalysis.h"
#include "imlab/statement/QueryStatement.h"
#include "imlab/statement/Statement.h"
#include <array>
#include <sstream>
//---------------------------------------------------------------------------
using namespace imlab;
//---------------------------------------------------------------------------
namespace test {
//---------------------------------------------------------------------------
std::unique_ptr<statement::Statement> getStatement(imlab::Database& db, std::string query) {
    std::cout << "running: " << query << std::endl;
    std::stringstream s;
    s << query;
    parser::ParseContext pc;
    auto r = pc.Parse(s);
    std::vector<std::unique_ptr<statement::Statement>> statements;
    statements.reserve(r.size());
    semana::SemanticAnalysis semana;
    for (auto& ast : r) {
        try {
            auto statement = semana.buildStatement(*ast, db);
            return statement;
        } catch (imlab::RuntimeException& e) {
            std::cerr << e.getMessage();
            assert(false);
        } catch (std::exception& e) {
            throw e;
        }
    }
    return nullptr;
}
//---------------------------------------------------------------------------
TEST(OptimizerTest, PushDownSelectionAndBuildJoins) {
    imlab::Database db;
    auto create1 = getStatement(db, "create table foo (a integer not null);");
    create1->run(db);
    auto create2 = getStatement(db, "create table bar (b integer not null);");
    create2->run(db);

    auto stmt = getStatement(db, "select * from foo f, bar b where f.a = 1234 and f.a = b.b;");
    ASSERT_TRUE(stmt);
    ASSERT_EQ(stmt->getType(), imlab::statement::Statement::Type::QueryStatementType);
    {
        auto queryStmt = static_cast<imlab::statement::QueryStatement*>(stmt.get());
        ASSERT_TRUE(queryStmt->getTree());
        auto tree = queryStmt->getTree();
        ASSERT_EQ(tree->getOperatorType(), imlab::algebra::Operator::OperatorType::Print);
        auto print = static_cast<const imlab::algebra::Print*>(tree);
        ASSERT_EQ(print->getInput()->getOperatorType(), imlab::algebra::Operator::OperatorType::Select);
        auto select1 = static_cast<const imlab::algebra::Select*>(print->getInput());
        ASSERT_EQ(select1->getInput()->getOperatorType(), imlab::algebra::Operator::OperatorType::Select);
        auto select2 = static_cast<const imlab::algebra::Select*>(select1->getInput());
        ASSERT_EQ(select2->getInput()->getOperatorType(), imlab::algebra::Operator::OperatorType::InnerJoin);
        auto innerJoin = static_cast<const imlab::algebra::InnerJoin*>(select2->getInput());
        ASSERT_EQ(innerJoin->getLeft()->getOperatorType(), imlab::algebra::Operator::OperatorType::TableScan);
        ASSERT_EQ(innerJoin->getRight()->getOperatorType(), imlab::algebra::Operator::OperatorType::TableScan);
    }

    // now optimize the statement
    stmt->optimize(imlab::OptimizerPass::PredicatePushdown);
    {
        auto queryStmt = static_cast<imlab::statement::QueryStatement*>(stmt.get());
        ASSERT_TRUE(queryStmt->getTree());
        auto tree = queryStmt->getTree();
        ASSERT_EQ(tree->getOperatorType(), imlab::algebra::Operator::OperatorType::Print);
        auto print = static_cast<const imlab::algebra::Print*>(tree);
        ASSERT_EQ(print->getInput()->getOperatorType(), imlab::algebra::Operator::OperatorType::InnerJoin);
        auto innerJoin = static_cast<const imlab::algebra::InnerJoin*>(print->getInput());
        ASSERT_EQ(innerJoin->getLeft()->getOperatorType(), imlab::algebra::Operator::OperatorType::Select);
        ASSERT_EQ(innerJoin->getRight()->getOperatorType(), imlab::algebra::Operator::OperatorType::TableScan);
    }
}
//---------------------------------------------------------------------------
} // namespace test
//---------------------------------------------------------------------------