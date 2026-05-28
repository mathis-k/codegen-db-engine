// ---------------------------------------------------------------------------
// IMLAB
// ---------------------------------------------------------------------------

#include "imlab/parser/AST.h"
#include "imlab/parser/ParseContext.h"
#include <sstream>
#include <vector>
#include <gtest/gtest.h>

using Type = imlab::Type;
using ParseContext = imlab::parser::ParseContext;

namespace test {
    namespace {
        void validateBinaryExpression(const imlab::parser::AST *ast, auto leftValidation, auto rightValidation) {
            ASSERT_EQ(ast->getType(), imlab::parser::AST::BinaryExpressionType);
            auto exprPtr = static_cast<const imlab::parser::BinaryExpression *>(ast);
            leftValidation(exprPtr);
            rightValidation(exprPtr);
        }

        void validateTableRef(const imlab::parser::AST *ast, std::string_view table, std::string_view alias) {
            ASSERT_EQ(ast->getType(), imlab::parser::AST::TableRefType);
            auto tableRefPtr = static_cast<const imlab::parser::TableRef *>(ast);
            ASSERT_EQ(tableRefPtr->getTable(), table);
            ASSERT_EQ(tableRefPtr->getAlias(), alias);
        }

        void validateColdId(const imlab::parser::AST *ast, std::string_view table, std::string_view column) {
            ASSERT_EQ(ast->getType(), imlab::parser::AST::ColIdType);
            auto colIdPtr = static_cast<const imlab::parser::ColId *>(ast);
            ASSERT_EQ(colIdPtr->getTable(), table);
            ASSERT_EQ(colIdPtr->getColumn(), column);
        }

        void validateLiteral(const imlab::parser::AST *ast, std::string_view literal) {
            ASSERT_EQ(ast->getType(), imlab::parser::AST::LiteralType);
            auto literalPtr = static_cast<const imlab::parser::Literal *>(ast);
            ASSERT_EQ(literalPtr->getLiteralValue(), literal);
        }
    } // namespace

    TEST(ParserTest, QuerySingleTableNoAlias) {
        std::istringstream in("select * from students;");
        ParseContext spc;
        auto parseTrees = spc.Parse(in);
        ASSERT_EQ(parseTrees.size(), 1);
        ASSERT_EQ(parseTrees[0]->getType(), imlab::parser::AST::QueryType);
        auto queryPtr = static_cast<const imlab::parser::Query *>(parseTrees[0]);

        ASSERT_EQ(queryPtr->getTargets().size(), 0);

        ASSERT_EQ(queryPtr->getFrom().size(), 1);
        validateTableRef(queryPtr->getFrom()[0], "students", "");

        ASSERT_EQ(queryPtr->getWhere().size(), 0);
    }

    TEST(ParserTest, QuerySingleTableNoAliasOneTarget) {
        std::istringstream in("select matrnr from students;");
        ParseContext spc;
        auto parseTrees = spc.Parse(in);
        ASSERT_EQ(parseTrees.size(), 1);
        ASSERT_EQ(parseTrees[0]->getType(), imlab::parser::AST::QueryType);
        auto queryPtr = static_cast<const imlab::parser::Query *>(parseTrees[0]);

        ASSERT_EQ(queryPtr->getTargets().size(), 1);
        validateColdId(queryPtr->getTargets()[0], "", "matrnr");

        ASSERT_EQ(queryPtr->getFrom().size(), 1);
        validateTableRef(queryPtr->getFrom()[0], "students", "");

        ASSERT_EQ(queryPtr->getWhere().size(), 0);
    }

    TEST(ParserTest, QuerySingleTableNoAliasMultipleTargets) {
        std::istringstream in("select matrnr, name from students;");
        ParseContext spc;
        auto parseTrees = spc.Parse(in);
        ASSERT_EQ(parseTrees.size(), 1);
        ASSERT_EQ(parseTrees[0]->getType(), imlab::parser::AST::QueryType);
        auto queryPtr = static_cast<const imlab::parser::Query *>(parseTrees[0]);

        ASSERT_EQ(queryPtr->getTargets().size(), 2);
        validateColdId(queryPtr->getTargets()[0], "", "matrnr");
        validateColdId(queryPtr->getTargets()[1], "", "name");

        ASSERT_EQ(queryPtr->getFrom().size(), 1);
        validateTableRef(queryPtr->getFrom()[0], "students", "");

        ASSERT_EQ(queryPtr->getWhere().size(), 0);
    }

    TEST(ParserTest, QuerySingleTableWithAlias) {
        std::istringstream in("select * from students s;");
        ParseContext spc;
        auto parseTrees = spc.Parse(in);
        ASSERT_EQ(parseTrees.size(), 1);
        ASSERT_EQ(parseTrees[0]->getType(), imlab::parser::AST::QueryType);
        auto queryPtr = static_cast<const imlab::parser::Query *>(parseTrees[0]);

        ASSERT_EQ(queryPtr->getTargets().size(), 0);

        ASSERT_EQ(queryPtr->getFrom().size(), 1);
        validateTableRef(queryPtr->getFrom()[0], "students", "s");

        ASSERT_EQ(queryPtr->getWhere().size(), 0);
    }

    TEST(ParserTest, QuerySingleTableWithAliasOneTarget) {
        std::istringstream in("select s.matrnr from students s;");
        ParseContext spc;
        auto parseTrees = spc.Parse(in);
        ASSERT_EQ(parseTrees.size(), 1);
        ASSERT_EQ(parseTrees[0]->getType(), imlab::parser::AST::QueryType);
        auto queryPtr = static_cast<const imlab::parser::Query *>(parseTrees[0]);

        ASSERT_EQ(queryPtr->getTargets().size(), 1);
        validateColdId(queryPtr->getTargets()[0], "s", "matrnr");

        ASSERT_EQ(queryPtr->getFrom().size(), 1);
        validateTableRef(queryPtr->getFrom()[0], "students", "s");

        ASSERT_EQ(queryPtr->getWhere().size(), 0);
    }

    TEST(ParserTest, QuerySingleTableWithAliasMultipleTargets) {
        std::istringstream in("select s.matrnr, s.name from students s;");
        ParseContext spc;
        auto parseTrees = spc.Parse(in);
        ASSERT_EQ(parseTrees.size(), 1);
        ASSERT_EQ(parseTrees[0]->getType(), imlab::parser::AST::QueryType);
        auto queryPtr = static_cast<const imlab::parser::Query *>(parseTrees[0]);

        ASSERT_EQ(queryPtr->getTargets().size(), 2);
        validateColdId(queryPtr->getTargets()[0], "s", "matrnr");
        validateColdId(queryPtr->getTargets()[1], "s", "name");

        ASSERT_EQ(queryPtr->getFrom().size(), 1);
        validateTableRef(queryPtr->getFrom()[0], "students", "s");

        ASSERT_EQ(queryPtr->getWhere().size(), 0);
    }

    TEST(ParserTest, QueryMultipleTablesNoAlias) {
        std::istringstream in("select * from students, attend, lectures;");
        ParseContext spc;
        auto parseTrees = spc.Parse(in);
        ASSERT_EQ(parseTrees.size(), 1);
        ASSERT_EQ(parseTrees[0]->getType(), imlab::parser::AST::QueryType);
        auto queryPtr = static_cast<const imlab::parser::Query *>(parseTrees[0]);

        ASSERT_EQ(queryPtr->getTargets().size(), 0);

        ASSERT_EQ(queryPtr->getFrom().size(), 3);
        validateTableRef(queryPtr->getFrom()[0], "students", "");
        validateTableRef(queryPtr->getFrom()[1], "attend", "");
        validateTableRef(queryPtr->getFrom()[2], "lectures", "");

        ASSERT_EQ(queryPtr->getWhere().size(), 0);
    }

    TEST(ParserTest, QueryMultipleTablesWithAlias) {
        std::istringstream in("select * from students s, attend a, lectures l;");
        ParseContext spc;
        auto parseTrees = spc.Parse(in);
        ASSERT_EQ(parseTrees.size(), 1);
        ASSERT_EQ(parseTrees[0]->getType(), imlab::parser::AST::QueryType);
        auto queryPtr = static_cast<const imlab::parser::Query *>(parseTrees[0]);

        ASSERT_EQ(queryPtr->getTargets().size(), 0);

        ASSERT_EQ(queryPtr->getFrom().size(), 3);
        validateTableRef(queryPtr->getFrom()[0], "students", "s");
        validateTableRef(queryPtr->getFrom()[1], "attend", "a");
        validateTableRef(queryPtr->getFrom()[2], "lectures", "l");

        ASSERT_EQ(queryPtr->getWhere().size(), 0);
    }

    TEST(ParserTest, QuerySingleTableWithOneSelection) {
        std::istringstream in("select * from students s where s.matrnr = 1234;");
        ParseContext spc;
        auto parseTrees = spc.Parse(in);
        ASSERT_EQ(parseTrees.size(), 1);
        ASSERT_EQ(parseTrees[0]->getType(), imlab::parser::AST::QueryType);
        auto queryPtr = static_cast<const imlab::parser::Query *>(parseTrees[0]);

        ASSERT_EQ(queryPtr->getTargets().size(), 0);

        ASSERT_EQ(queryPtr->getFrom().size(), 1);
        validateTableRef(queryPtr->getFrom()[0], "students", "s");

        ASSERT_EQ(queryPtr->getWhere().size(), 1);
        validateBinaryExpression(queryPtr->getWhere()[0],
                                 [](const imlab::parser::BinaryExpression *ast) {
                                     validateColdId(ast->getLeft(), "s", "matrnr");
                                 }, [](const imlab::parser::BinaryExpression *ast) {
                                     validateLiteral(ast->getRight(), "1234");
                                 });
    }

    TEST(ParserTest, QuerySingleTableWithMultipleSelections) {
        std::istringstream in("select * from students s where s.name = 'foo' and s.matrnr = 1234;");
        ParseContext spc;
        auto parseTrees = spc.Parse(in);
        ASSERT_EQ(parseTrees.size(), 1);
        ASSERT_EQ(parseTrees[0]->getType(), imlab::parser::AST::QueryType);
        auto queryPtr = static_cast<const imlab::parser::Query *>(parseTrees[0]);

        ASSERT_EQ(queryPtr->getTargets().size(), 0);

        ASSERT_EQ(queryPtr->getFrom().size(), 1);
        validateTableRef(queryPtr->getFrom()[0], "students", "s");

        ASSERT_EQ(queryPtr->getWhere().size(), 2);
        validateBinaryExpression(queryPtr->getWhere()[0],
                                 [](const imlab::parser::BinaryExpression *ast) {
                                     validateColdId(ast->getLeft(), "s", "name");
                                 }, [](const imlab::parser::BinaryExpression *ast) {
                                     validateLiteral(ast->getRight(), "foo");
                                 });
        validateBinaryExpression(queryPtr->getWhere()[1],
                                 [](const imlab::parser::BinaryExpression *ast) {
                                     validateColdId(ast->getLeft(), "s", "matrnr");
                                 }, [](const imlab::parser::BinaryExpression *ast) {
                                     validateLiteral(ast->getRight(), "1234");
                                 });
    }

    TEST(ParserTest, QuerySingleTableAllComparisonOperators) {
        std::vector<std::string> ops = {
            "=", "!=", "<", "<=", ">", ">="
        };
        std::vector<imlab::parser::BinaryExpression::SubType> expectedOps = {
            imlab::parser::BinaryExpression::EQ,
            imlab::parser::BinaryExpression::NEQ,
            imlab::parser::BinaryExpression::LT,
            imlab::parser::BinaryExpression::LTE,
            imlab::parser::BinaryExpression::GT,
            imlab::parser::BinaryExpression::GTE
        };

        for (size_t i = 0; i < ops.size(); ++i) {
            std::ostringstream query;
            query << "select * from students s where s.matrnr " << ops[i] << " 42;";
            std::istringstream in(query.str());

            ParseContext spc;
            auto parseTrees = spc.Parse(in);
            ASSERT_EQ(parseTrees.size(), 1);

            auto q = static_cast<const imlab::parser::Query *>(parseTrees[0]);
            ASSERT_EQ(q->getWhere().size(), 1);

            validateBinaryExpression(q->getWhere()[0],
                                     [](const imlab::parser::BinaryExpression *e) {
                                         validateColdId(e->getLeft(), "s", "matrnr");
                                     },
                                     [](const imlab::parser::BinaryExpression *e) {
                                         validateLiteral(e->getRight(), "42");
                                     });

            ASSERT_EQ(static_cast<const imlab::parser::BinaryExpression *>(q->getWhere()[0])->getOp(), expectedOps[i]);
        }
    }

    TEST(ParserTest, QuerySingleTableNumericLiteral) {
        std::istringstream in("select * from students where note <= 1.75;");
        ParseContext spc;
        auto parseTrees = spc.Parse(in);
        ASSERT_EQ(parseTrees.size(), 1);
        auto q = static_cast<const imlab::parser::Query *>(parseTrees[0]);
        ASSERT_EQ(q->getWhere().size(), 1);
        auto expr = static_cast<const imlab::parser::BinaryExpression *>(q->getWhere()[0]);
        validateColdId(expr->getLeft(), "", "note");
        validateLiteral(expr->getRight(), "1.75");
    }

    TEST(ParserTest, QueryTextLiteralAndComparison) {
        std::istringstream in("select * from students s where s.name = 'Alice';");
        ParseContext spc;
        auto parseTrees = spc.Parse(in);
        ASSERT_EQ(parseTrees.size(), 1);
        auto q = static_cast<const imlab::parser::Query *>(parseTrees[0]);
        ASSERT_EQ(q->getWhere().size(), 1);
        auto expr = static_cast<const imlab::parser::BinaryExpression *>(q->getWhere()[0]);
        validateColdId(expr->getLeft(), "s", "name");
        validateLiteral(expr->getRight(), "Alice");
    }

    TEST(ParserTest, QueryMultipleConditionsAndOperators) {
        std::istringstream in("select * from students s where s.matrnr >= 1000 and s.note < 2.5 and s.name != 'Max';");
        ParseContext spc;
        auto parseTrees = spc.Parse(in);
        ASSERT_EQ(parseTrees.size(), 1);
        auto q = static_cast<const imlab::parser::Query *>(parseTrees[0]);
        ASSERT_EQ(q->getWhere().size(), 3);
        validateBinaryExpression(q->getWhere()[0],
                                 [](const imlab::parser::BinaryExpression *e) {
                                     validateColdId(e->getLeft(), "s", "matrnr");
                                 },
                                 [](const imlab::parser::BinaryExpression *e) {
                                     validateLiteral(e->getRight(), "1000");
                                 });
        validateBinaryExpression(q->getWhere()[1],
                                 [](const imlab::parser::BinaryExpression *e) {
                                     validateColdId(e->getLeft(), "s", "note");
                                 },
                                 [](const imlab::parser::BinaryExpression *e) {
                                     validateLiteral(e->getRight(), "2.5");
                                 });
        validateBinaryExpression(q->getWhere()[2],
                                 [](const imlab::parser::BinaryExpression *e) {
                                     validateColdId(e->getLeft(), "s", "name");
                                 },
                                 [](const imlab::parser::BinaryExpression *e) {
                                     validateLiteral(e->getRight(), "Max");
                                 });
    }

    TEST(ParserTest, QueryMultipleTablesWithMixedTargets) {
        std::istringstream in("select s.matrnr, a.lnr from students s, attend a where s.matrnr = a.matrnr;");
        ParseContext spc;
        auto parseTrees = spc.Parse(in);
        ASSERT_EQ(parseTrees.size(), 1);
        auto q = static_cast<const imlab::parser::Query *>(parseTrees[0]);

        ASSERT_EQ(q->getTargets().size(), 2);
        validateColdId(q->getTargets()[0], "s", "matrnr");
        validateColdId(q->getTargets()[1], "a", "lnr");

        ASSERT_EQ(q->getFrom().size(), 2);
        validateTableRef(q->getFrom()[0], "students", "s");
        validateTableRef(q->getFrom()[1], "attend", "a");

        ASSERT_EQ(q->getWhere().size(), 1);
        auto expr = static_cast<const imlab::parser::BinaryExpression *>(q->getWhere()[0]);
        validateColdId(expr->getLeft(), "s", "matrnr");
        validateColdId(expr->getRight(), "a", "matrnr");
    }

    TEST(ParserTest, QueryWithoutWhereClause) {
        std::istringstream in("select name, matrnr from students;");
        ParseContext spc;
        auto parseTrees = spc.Parse(in);
        ASSERT_EQ(parseTrees.size(), 1);
        auto q = static_cast<const imlab::parser::Query *>(parseTrees[0]);
        ASSERT_EQ(q->getTargets().size(), 2);
        validateColdId(q->getTargets()[0], "", "name");
        validateColdId(q->getTargets()[1], "", "matrnr");
        ASSERT_TRUE(q->getWhere().empty());
    }

    TEST(ParserTest, QueryAllColumnsFromMultipleTables) {
        std::istringstream in("select * from students s, attend a;");
        ParseContext spc;
        auto parseTrees = spc.Parse(in);
        ASSERT_EQ(parseTrees.size(), 1);
        auto q = static_cast<const imlab::parser::Query *>(parseTrees[0]);
        ASSERT_EQ(q->getFrom().size(), 2);
        validateTableRef(q->getFrom()[0], "students", "s");
        validateTableRef(q->getFrom()[1], "attend", "a");
        ASSERT_TRUE(q->getWhere().empty());
    }
} // namespace test
