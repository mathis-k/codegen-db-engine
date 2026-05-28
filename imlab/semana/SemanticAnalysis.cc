//------------------------------------------------------------
#include "imlab/semana/SemanticAnalysis.h"

#include <fstream>
#include <unordered_set>
#include <imlab/runtime/RuntimeException.h>
#include <imlab/statement/CreateTableStatement.h>
#include <imlab/statement/CopyTableStatement.h>
#include "imlab/algebra/Expression.h"
#include "imlab/algebra/IU.h"
#include "imlab/algebra/Operator.h"
#include "imlab/statement/Statement.h"
#include <memory>
#include <fmt/format.h>

#include "imlab/algebra/BinaryExpression.h"
#include "imlab/algebra/Const.h"
#include "imlab/algebra/InnerJoin.h"
#include "imlab/algebra/IURef.h"
#include "imlab/algebra/Print.h"
#include "imlab/algebra/Select.h"
#include "imlab/algebra/TableScan.h"
#include "imlab/statement/QueryStatement.h"

//------------------------------------------------------------
namespace imlab::semana {
    //---------------------------------------------------------------------------
    std::unique_ptr<statement::Statement> SemanticAnalysis::buildStatement(const parser::AST &input, Database &db) {
        switch (input.getType()) {
            case parser::AST::ASTType::CreateTableType: return analyzeCreateTable(*dynamic_cast<const parser::CreateTable *>(&input), db);
            case parser::AST::ASTType::CopyTableType: return analyzeCopyTable(*dynamic_cast<const parser::CopyTable *>(&input), db);
            case parser::AST::ASTType::QueryType: return analyzeSelectStmt(*dynamic_cast<const parser::Query *>(&input), db);
            default: ;
        }
        return nullptr;
    }

    //------------------------------------------------------------
    std::unique_ptr<statement::Statement> SemanticAnalysis::analyzeCreateTable(const parser::CreateTable &create, Database &db) {
        if (db.hasTable(create.getTable().id)) {
            throw RuntimeException("Table " + create.getTable().id + " already exists.");
        }

        std::unordered_set<std::string> seen;
        for (const auto &col: create.getTable().columns) {
            if (!seen.insert(col.id).second) {
                throw RuntimeException(
                    "Duplicate column name '" + col.id + "' in table '" + create.getTable().id + "'.");
            }
        }

        std::unordered_set<std::string> pk_seen;
        for (const auto &col: create.getTable().primary_key) {
            if (!pk_seen.insert(col.id).second) {
                throw RuntimeException("Duplicate column '" + col.id + "' in PRIMARY KEY definition.");
            }
        }

        return std::make_unique<statement::CreateTableStatement>(create.getTable());
    }

    //------------------------------------------------------------
    std::unique_ptr<statement::Statement> SemanticAnalysis::analyzeCopyTable(const parser::CopyTable &copy, Database &db) {
        const auto table = std::string(copy.getTable());
        const auto file = std::string(copy.getFile());
        const auto delimiter = std::string(copy.getDelimiter());

        if (!db.hasTable(table)) {
            throw RuntimeException("Table '" + table + "' does not exist.");
        }

        auto &tbl = db.getTable(table);
        if (tbl.schema.columns.empty()) {
            throw RuntimeException("Table '" + table + "' has no columns — cannot copy into it.");
        }

        if (file.empty()) {
            throw RuntimeException("COPY file path cannot be empty.");
        }
        std::ifstream f(file);
        if (!f.good()) {
            throw RuntimeException("COPY source file '" + file + "' not found or not readable.");
        }

        if (delimiter.empty() || delimiter.size() != 1) {
            throw RuntimeException("COPY delimiter must be a single character.");
        }

        if (delimiter == "\n" || delimiter == "\r") {
            throw RuntimeException("COPY delimiter cannot be a newline character.");
        }

        return std::make_unique<statement::CopyTableStatement>(std::string(copy.getTable()),
                                                               std::string(copy.getFile()),
                                                               std::string(copy.getDelimiter()));
    }

    //------------------------------------------------------------
    std::unique_ptr<statement::Statement> SemanticAnalysis::analyzeSelectStmt(const parser::Query &query, Database &db) {
        algebra::Scope scope;

        auto tree = analyzeSubquery(query, db, scope);

        std::vector<algebra::Print::Output> outputs;

        if (query.getTargets().empty()) {
            for (auto *fromNode : query.getFrom()) {
                const auto *tableRef = dynamic_cast<const parser::TableRef *>(fromNode);
                if (!tableRef) continue;

                const auto tableName = std::string(tableRef->getTable());
                const auto alias = std::string(tableRef->getAlias());

                for (auto &tbl = db.getTable(tableName); auto &[colName, colType] : tbl.schema.columns) {
                    const algebra::IU *iu = scope.resolve(alias.empty() ? tableName : alias, colName);
                    if (!iu) {
                        throw RuntimeException(fmt::format("Column '{}' not found in scope.", colName));
                    }
                    outputs.push_back({colName, std::make_unique<algebra::IURef>(iu)});
                }
            }
        } else {
            for (const auto &target_ast: query.getTargets()) {
                if (target_ast->getType() == parser::AST::ColIdType) {
                    const auto &col = *dynamic_cast<const parser::ColId *>(target_ast);
                    auto expr = analyzeColId(col, db, scope);
                    outputs.push_back({col.getColumn(), std::move(expr)});
                } else {
                    throw RuntimeException("Unsupported target type in SELECT statement");
                }
            }
        }

        auto print = std::make_unique<algebra::Print>(std::move(tree), std::move(outputs));

        return std::make_unique<statement::QueryStatement>(std::move(print));
    }

    //------------------------------------------------------------
    std::unique_ptr<algebra::Operator> SemanticAnalysis::analyzeSubquery(const parser::Query &query, Database &db, algebra::Scope &scope) {
        auto from = analyzeFrom(query.getFrom(), db, scope);
        auto where = analyzeWhere(query.getWhere(), db, scope, std::move(from));
        return where;
    }

    //------------------------------------------------------------
    std::unique_ptr<algebra::Operator> SemanticAnalysis::analyzeFrom(const std::vector<parser::AST *> &from, Database &db, algebra::Scope &scope) {
        if (from.empty()) {
            throw RuntimeException("FROM clause cannot be empty.");
        }
        auto left = analyzeTableRef(*dynamic_cast<const parser::TableRef *>(from[0]), db, scope);
        if (from.size() == 1) {
            return left;
        }
        std::unique_ptr<algebra::Operator> current = std::move(left);
        for (size_t i = 1; i < from.size(); i++) {
            auto right = analyzeTableRef(*dynamic_cast<const parser::TableRef *>(from[i]), db, scope);
            current = std::make_unique<algebra::InnerJoin>(std::move(current), std::move(right), nullptr);
        }
        return current;
    }

    //------------------------------------------------------------
    std::unique_ptr<algebra::Operator> SemanticAnalysis::analyzeWhere(const std::vector<parser::AST *> &conditions, Database &db, algebra::Scope &scope, std::unique_ptr<algebra::Operator> input) {
        if (conditions.empty()) {
            return input;
        }

        for (const auto &cond_ast: conditions) {
            if (cond_ast->getType() != parser::AST::BinaryExpressionType) {
                throw RuntimeException("Unsupported condition type in WHERE clause");
            }
            const auto &cond = *dynamic_cast<const parser::BinaryExpression *>(cond_ast);
            auto expr = analyzeBinaryExpression(cond, db, scope);
            input = std::make_unique<algebra::Select>(std::move(input), std::move(expr));
        }

        return input;
    }

    //------------------------------------------------------------
    std::unique_ptr<algebra::Operator> SemanticAnalysis::analyzeTableRef(const parser::TableRef &tableRef, Database &db, algebra::Scope &scope) {
        const auto tableName = std::string(tableRef.getTable());
        const auto tableAlias = std::string(tableRef.getAlias());

        if (!db.hasTable(tableName)) {
            throw RuntimeException("Table '" + tableName + "' does not exist.");
        }

        auto &table = db.getTable(tableName);

        static unsigned id = 0;
        auto scan = std::make_unique<algebra::TableScan>(tableName, id++);
        auto& scanRef = *scan;

        auto &vec = scanRef.ius();
        vec.reserve(table.schema.columns.size());
        for (size_t i = 0; i < table.schema.columns.size(); ++i) {
            const auto &[id_, type] = table.schema.columns[i];
            vec.emplace_back(id_, type, static_cast<int>(i), &table);
        }

        scope.add_table(tableName, tableAlias, vec);

        return scan;
    }

    //------------------------------------------------------------
    std::unique_ptr<algebra::Expression> SemanticAnalysis::analyzeBinaryExpression(const parser::BinaryExpression &expression, Database &db, const algebra::Scope &scope) {
        const auto &left_col = *dynamic_cast<const parser::ColId *>(expression.getLeft());
        auto left_expr = analyzeColId(left_col, db, scope);

        std::unique_ptr<algebra::Expression> right_expr;
        if (expression.getRight()->getType() == parser::AST::ColIdType) {
            const auto &right_col = *dynamic_cast<const parser::ColId *>(expression.getRight());
            right_expr = analyzeColId(right_col, db, scope);
        } else if (expression.getRight()->getType() == parser::AST::LiteralType) {
            const auto &lit = *dynamic_cast<const parser::Literal *>(expression.getRight());
            right_expr = analyzeLiteral(lit, db, scope);
        } else {
            throw RuntimeException("Unsupported right-hand operand type in binary expression");
        }

        algebra::BinaryExpression::Op op;
        switch (expression.getOp()) {
            case parser::BinaryExpression::SubType::EQ:
                op = algebra::BinaryExpression::Equal;
                break;
            case parser::BinaryExpression::SubType::NEQ:
                op = algebra::BinaryExpression::NotEqual;
                break;
            case parser::BinaryExpression::SubType::LT:
                op = algebra::BinaryExpression::LessThan;
                break;
            case parser::BinaryExpression::SubType::LTE:
                op = algebra::BinaryExpression::LessEqual;
                break;
            case parser::BinaryExpression::SubType::GT:
                op = algebra::BinaryExpression::GreaterThan;
                break;
            case parser::BinaryExpression::SubType::GTE:
                op = algebra::BinaryExpression::GreaterEqual;
                break;
            default: throw RuntimeException("Unknown comparison operator");
        }

        return std::make_unique<algebra::BinaryExpression>(op, std::move(left_expr), std::move(right_expr));
    }

    //------------------------------------------------------------
    std::unique_ptr<algebra::Expression> SemanticAnalysis::analyzeColId(const parser::ColId &colId, Database &, const algebra::Scope &scope) {
        auto* iu = scope.resolve(std::string(colId.getTable()), std::string(colId.getColumn()));
        if (iu == nullptr) {
            throw RuntimeException(fmt::format("Column '{}' not found in scope.", colId.getColumn()));
        }
        return std::make_unique<algebra::IURef>(iu);
    }

    //------------------------------------------------------------
    std::unique_ptr<algebra::Expression> SemanticAnalysis::analyzeLiteral(const parser::Literal &ast, Database &, const algebra::Scope &) {
        auto approxType = [](const parser::Literal &literal) {
            switch (literal.getSubType()) {
                case parser::Literal::SubType::Integer: return Type::Integer();
                case parser::Literal::SubType::Text: return Type::Text();
                case parser::Literal::SubType::Numeric:
                    int before = 0, after = 0;
                    bool foundDot = false;
                    for (char c: literal.literal) {
                        if (c == '.') {
                            foundDot = true;
                            continue;
                        }
                        if (isdigit(c)) {
                            if (!foundDot) {
                                before++;
                            } else {
                                after++;
                            }
                        }
                    }

                    return Type::Numeric(before + after, after);
            }
            std::unreachable();
        };
        return std::make_unique<algebra::Const>(std::string(ast.getLiteralValue()), approxType(ast));
    }

    //------------------------------------------------------------
} // namespace imlab::semana
