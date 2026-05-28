// ---------------------------------------------------------------------------
// IMLAB
// ---------------------------------------------------------------------------

#include "imlab/semana/SemanticAnalysis.h"
#include "imlab/Database.h"
#include "imlab/algebra/IU.h"
#include "imlab/algebra/InnerJoin.h"
#include "imlab/algebra/Print.h"
#include "imlab/algebra/Select.h"
#include "imlab/algebra/TableScan.h"
#include "imlab/parser/AST.h"
#include "imlab/parser/ParseContext.h"
#include "imlab/runtime/RuntimeException.h"
#include "imlab/statement/CopyTableStatement.h"
#include "imlab/statement/CreateTableStatement.h"
#include "imlab/statement/QueryStatement.h"
#include "imlab/statement/Statement.h"
#include <fstream>
#include <sstream>
#include <vector>
#include <gtest/gtest.h>

using Type = imlab::Type;
using ParseContext = imlab::parser::ParseContext;
using SemanticAnalysis = imlab::semana::SemanticAnalysis;
using Database = imlab::Database;

namespace test {

namespace {
void writeToFile(const std::string& fileName, const std::string& content) {
    std::ofstream f(fileName);
    f << content;
}
} // namespace

TEST(SemanaTest, SchemaParseEmptyTable) {
    // parse the statement
    std::istringstream in("create table foo ();");
    ParseContext spc;
    auto parseTrees = spc.Parse(in);
    ASSERT_EQ(parseTrees.size(), 1);
    // run the semantic analysis on the parsed ast
    Database db;
    SemanticAnalysis s;
    auto statement = s.buildStatement(*parseTrees[0], db);
    ASSERT_TRUE(statement);
    // check the returned statement
    ASSERT_EQ(statement->getType(), imlab::statement::Statement::Type::CreateTableStatementType);
    auto stmtPtr = static_cast<imlab::statement::CreateTableStatement*>(statement.get());
    auto& table = stmtPtr->getTable();
    ASSERT_EQ(table.id, "foo");
    ASSERT_TRUE(table.columns.empty());
    ASSERT_TRUE(table.primary_key.empty());
}

TEST(SemanaTest, CopyWithoutDelimiterError) {
    Database db;

    std::istringstream in(R"SQLSCHEMA(
        copy foo from 'bar/foo';
    )SQLSCHEMA");
    ParseContext spc;
    auto parseTrees = spc.Parse(in);
    ASSERT_EQ(parseTrees.size(), 1);
    // run the semantic analysis on the parsed ast
    SemanticAnalysis s;
    ASSERT_THROW(s.buildStatement(*parseTrees[0], db), imlab::RuntimeException);
}

TEST(SemanaTest, CopyWithoutDelimiter) {
    // generate to file imlabtemp
    writeToFile("imlabtemp", "1\n");

    Database db;
    {
        // create table foo first, otherwise the semantic analysis does not find it
        std::istringstream in("create table foo (a integer not null);");
        ParseContext spc;
        auto parseTrees = spc.Parse(in);
        SemanticAnalysis s;
        auto statement = s.buildStatement(*parseTrees[0], db);
        ASSERT_TRUE(statement);
        statement->run(db);
    }

    std::istringstream in(R"SQLSCHEMA(
        copy foo from 'imlabtemp';
    )SQLSCHEMA");
    ParseContext spc;
    auto parseTrees = spc.Parse(in);
    ASSERT_EQ(parseTrees.size(), 1);
    // run the semantic analysis on the parsed ast
    SemanticAnalysis s;
    auto statement = s.buildStatement(*parseTrees[0], db);
    ASSERT_TRUE(statement);
    // check the returned statement
    ASSERT_EQ(statement->getType(), imlab::statement::Statement::Type::CopyTableStatementType);
    auto stmtPtr = static_cast<imlab::statement::CopyTableStatement*>(statement.get());
    EXPECT_EQ(stmtPtr->getTable(), "foo");
    EXPECT_EQ(stmtPtr->getFile(), "imlabtemp");
    EXPECT_EQ(stmtPtr->getDelimiter(), "|");
    ASSERT_TRUE(stmtPtr);
    stmtPtr->run(db);

    auto rows = db.getTable("foo").rows;
    bool val1_found = false;
    for (const auto& row : rows) {
        if (std::get<imlab::Integer>(row[0].getValue()).value() == 1) {
            val1_found = true;
            break;
        }
    }
    ASSERT_TRUE(val1_found);
}

TEST(SemanaTest, QueryTableNotKnown) {
    Database db;

    std::istringstream in(R"SQLSCHEMA(
        select * from foo;
    )SQLSCHEMA");
    ParseContext spc;
    auto parseTrees = spc.Parse(in);
    ASSERT_EQ(parseTrees.size(), 1);
    // run the semantic analysis on the parsed ast
    SemanticAnalysis s;
    ASSERT_THROW(s.buildStatement(*parseTrees[0], db), imlab::RuntimeException);
}

TEST(SemanaTest, QueryTableScan) {
    Database db;
    {
        // create table foo first, otherwise the semantic analysis does not find it
        std::istringstream in("create table foo (a integer not null);");
        ParseContext spc;
        auto parseTrees = spc.Parse(in);
        SemanticAnalysis s;
        auto statement = s.buildStatement(*parseTrees[0], db);
        ASSERT_TRUE(statement);
        statement->run(db);
    }

    std::istringstream in(R"SQLSCHEMA(
        select * from foo;
    )SQLSCHEMA");
    ParseContext spc;
    auto parseTrees = spc.Parse(in);
    ASSERT_EQ(parseTrees.size(), 1);
    // run the semantic analysis on the parsed ast
    SemanticAnalysis s;
    auto statement = s.buildStatement(*parseTrees[0], db);
    ASSERT_TRUE(statement);
    // check the returned statement
    ASSERT_EQ(statement->getType(), imlab::statement::Statement::Type::QueryStatementType);
    auto stmtPtr = static_cast<imlab::statement::QueryStatement*>(statement.get());
    ASSERT_TRUE(stmtPtr->getTree());
    // the input operator should be a Print operator
    auto printPtr = dynamic_cast<const imlab::algebra::Print*>(stmtPtr->getTree());
    ASSERT_TRUE(printPtr);
    // under the Print operator is a TableScan
    auto tablePtr = dynamic_cast<const imlab::algebra::TableScan*>(printPtr->getInput());
    ASSERT_TRUE(tablePtr);
}

TEST(SemanaTest, QueryTableScanWithOutput) {
    Database db;
    {
        // create table foo first, otherwise the semantic analysis does not find it
        std::istringstream in("create table foo (a integer not null);");
        ParseContext spc;
        auto parseTrees = spc.Parse(in);
        SemanticAnalysis s;
        auto statement = s.buildStatement(*parseTrees[0], db);
        ASSERT_TRUE(statement);
        statement->run(db);
    }

    std::istringstream in(R"SQLSCHEMA(
        select a from foo;
    )SQLSCHEMA");
    ParseContext spc;
    auto parseTrees = spc.Parse(in);
    ASSERT_EQ(parseTrees.size(), 1);
    // run the semantic analysis on the parsed ast
    SemanticAnalysis s;
    auto statement = s.buildStatement(*parseTrees[0], db);
    ASSERT_TRUE(statement);
    // check the returned statement
    ASSERT_EQ(statement->getType(), imlab::statement::Statement::Type::QueryStatementType);
    auto stmtPtr = static_cast<imlab::statement::QueryStatement*>(statement.get());
    ASSERT_TRUE(stmtPtr->getTree());
    // the input operator should be a Print operator
    auto printPtr = dynamic_cast<const imlab::algebra::Print*>(stmtPtr->getTree());
    ASSERT_TRUE(printPtr);
    // under the Print operator is a TableScan
    auto tablePtr = dynamic_cast<const imlab::algebra::TableScan*>(printPtr->getInput());
    ASSERT_TRUE(tablePtr);
}

TEST(SemanaTest, QueryTableScanSelection) {
    Database db;
    {
        // create table foo first, otherwise the semantic analysis does not find it
        std::istringstream in("create table foo (a integer not null);");
        ParseContext spc;
        auto parseTrees = spc.Parse(in);
        SemanticAnalysis s;
        auto statement = s.buildStatement(*parseTrees[0], db);
        ASSERT_TRUE(statement);
        statement->run(db);
    }

    std::istringstream in(R"SQLSCHEMA(
        select * from foo where a = 1234;
    )SQLSCHEMA");
    ParseContext spc;
    auto parseTrees = spc.Parse(in);
    ASSERT_EQ(parseTrees.size(), 1);
    // run the semantic analysis on the parsed ast
    SemanticAnalysis s;
    auto statement = s.buildStatement(*parseTrees[0], db);
    ASSERT_TRUE(statement);
    // check the returned statement
    ASSERT_EQ(statement->getType(), imlab::statement::Statement::Type::QueryStatementType);
    auto stmtPtr = static_cast<imlab::statement::QueryStatement*>(statement.get());
    ASSERT_TRUE(stmtPtr->getTree());
    // the input operator should be a Print operator
    auto printPtr = dynamic_cast<const imlab::algebra::Print*>(stmtPtr->getTree());
    ASSERT_TRUE(printPtr);
    // under the Print operator is a Select
    auto selection = dynamic_cast<const imlab::algebra::Select*>(printPtr->getInput());
    ASSERT_TRUE(selection);
    // under the Select operator is a TableScan
    auto tableScan = dynamic_cast<const imlab::algebra::TableScan*>(selection->getInput());
    ASSERT_TRUE(tableScan);
}

TEST(SemanaTest, QueryTableScanSelectionColumnNotKnown) {
    Database db;
    {
        // create table foo first, otherwise the semantic analysis does not find it
        std::istringstream in("create table foo (a integer not null, b integer not null);");
        ParseContext spc;
        auto parseTrees = spc.Parse(in);
        SemanticAnalysis s;
        auto statement = s.buildStatement(*parseTrees[0], db);
        ASSERT_TRUE(statement);
        statement->run(db);
    }

    std::istringstream in(R"SQLSCHEMA(
        select * from foo where c = 1234 and d = 2345;
    )SQLSCHEMA");
    ParseContext spc;
    auto parseTrees = spc.Parse(in);
    ASSERT_EQ(parseTrees.size(), 1);
    // run the semantic analysis on the parsed ast
    SemanticAnalysis s;
    // should fail as c and d are not known
    ASSERT_THROW(s.buildStatement(*parseTrees[0], db), imlab::RuntimeException);
}

TEST(SemanaTest, QueryTableScanSelectionMultipleExpressions) {
    Database db;
    {
        // create table foo first, otherwise the semantic analysis does not find it
        std::istringstream in("create table foo (a integer not null, b integer not null);");
        ParseContext spc;
        auto parseTrees = spc.Parse(in);
        SemanticAnalysis s;
        auto statement = s.buildStatement(*parseTrees[0], db);
        ASSERT_TRUE(statement);
        statement->run(db);
    }

    std::istringstream in(R"SQLSCHEMA(
        select * from foo where a = 1234 and b = 2345;
    )SQLSCHEMA");
    ParseContext spc;
    auto parseTrees = spc.Parse(in);
    ASSERT_EQ(parseTrees.size(), 1);
    // run the semantic analysis on the parsed ast
    SemanticAnalysis s;
    auto statement = s.buildStatement(*parseTrees[0], db);
    ASSERT_TRUE(statement);
    // check the returned statement
    ASSERT_EQ(statement->getType(), imlab::statement::Statement::Type::QueryStatementType);
    auto stmtPtr = static_cast<imlab::statement::QueryStatement*>(statement.get());
    ASSERT_TRUE(stmtPtr->getTree());
    // the input operator should be a Print operator
    auto printPtr = dynamic_cast<const imlab::algebra::Print*>(stmtPtr->getTree());
    ASSERT_TRUE(printPtr);
    auto selection1 = dynamic_cast<const imlab::algebra::Select*>(printPtr->getInput());
    ASSERT_TRUE(selection1);
    auto selection2 = dynamic_cast<const imlab::algebra::Select*>(selection1->getInput());
    ASSERT_TRUE(selection2);
    auto tableScan = dynamic_cast<const imlab::algebra::TableScan*>(selection2->getInput());
    ASSERT_TRUE(tableScan);
}

TEST(SemanaTest, QueryJoin) {
    Database db;
    {
        // create table foo first, otherwise the semantic analysis does not find it
        std::istringstream in("create table foo(); create table bar();");
        ParseContext spc;
        auto parseTrees = spc.Parse(in);
        SemanticAnalysis s;
        for (auto& parseTree : parseTrees) {
            auto statement = s.buildStatement(*parseTree, db);
            ASSERT_TRUE(statement);
            statement->run(db);
        }
    }

    std::istringstream in(R"SQLQUERY(
        select * from foo, bar;
    )SQLQUERY");
    ParseContext spc;
    auto parseTrees = spc.Parse(in);
    ASSERT_EQ(parseTrees.size(), 1);
    // run the semantic analysis on the parsed ast
    SemanticAnalysis s;
    auto statement = s.buildStatement(*parseTrees[0], db);
    ASSERT_TRUE(statement);
    // check the returned statement
    ASSERT_EQ(statement->getType(), imlab::statement::Statement::Type::QueryStatementType);
    auto stmtPtr = static_cast<imlab::statement::QueryStatement*>(statement.get());
    ASSERT_TRUE(stmtPtr->getTree());
    // the input operator should be a Print operator
    auto printPtr = dynamic_cast<const imlab::algebra::Print*>(stmtPtr->getTree());
    ASSERT_TRUE(printPtr);
    auto join = dynamic_cast<const imlab::algebra::InnerJoin*>(printPtr->getInput());
    ASSERT_TRUE(join);
    auto tableScan1 = dynamic_cast<const imlab::algebra::TableScan*>(join->getLeft());
    ASSERT_TRUE(tableScan1);
    auto tableScan2 = dynamic_cast<const imlab::algebra::TableScan*>(join->getRight());
    ASSERT_TRUE(tableScan2);
}

} // namespace test