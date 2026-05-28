// ---------------------------------------------------------------------------------------------------
// IMLAB
// ---------------------------------------------------------------------------------------------------
%skeleton "lalr1.cc"
%require "3.0.4"
// ---------------------------------------------------------------------------------------------------
// Write a parser header file
%defines
// Define the parser class name
%define api.parser.class {Parser}
// Create the parser in our namespace
%define api.namespace { imlab::parser }
// Use C++ variant to store the values and get better type warnings (compared to "union")
%define api.value.type variant
// With variant-based values, symbols are handled as a whole in the scanner
%define api.token.constructor
// Prefix all tokens
%define api.token.prefix {PARSER_}
// Check if variants are constructed and destroyed properly
%define parse.assert
// Trace the parser
%define parse.trace
// Use verbose parser errors
%define parse.error verbose
// Enable location tracking.
%locations
// Pass the compiler as parameter to yylex/yyparse.
%param { imlab::parser::ParseContext &sc }
// ---------------------------------------------------------------------------------------------------
// Added to the header file and parser implementation before bison definitions.
// We include string for string tokens and forward declare the ParseContext.
%code requires {
#include <string>
#include <cerrno>
#include <climits>
#include <cstdlib>
#include <string>
#include <istream>
#include "imlab/parser/AST.h"
#include "imlab/parser/ParseContext.h"
#include "imlab/infra/Types.h"
#include "imlab/infra/Helper.h"
#include "imlab/statement/Statement.h"
#include "imlab/statement/CopyTableStatement.h"
#include "imlab/statement/CreateTableStatement.h"
}
// ---------------------------------------------------------------------------------------------------
// Import the compiler header in the implementation file
%code {
imlab::parser::Parser::symbol_type yylex(imlab::parser::ParseContext& sc);
}
// ---------------------------------------------------------------------------------------------------
%code {
template <class T>
static std::vector<std::unique_ptr<imlab::parser::AST>>
move_to_ast_vec(std::vector<std::unique_ptr<T>>& v) {
    std::vector<std::unique_ptr<imlab::parser::AST>> out;
    out.reserve(v.size());
    for (auto& p : v) out.push_back(std::move(p));
    v.clear();
    return out;
}
}

// Token definitions
%token <int>            INTEGER_VALUE   "integer_value"
%token <std::string>    NUMERIC_VALUE   "numeric_value"
%token <std::string>    S_LITERAL        "string_literal"
%token <std::string>    IDENTIFIER      "identifier"
%token BOOL             "bool"
%token INTEGER          "integer"
%token TIMESTAMP        "timestamp"
%token NUMERIC          "numeric"
%token CHAR             "char"
%token VARCHAR          "varchar"
%token TEXT             "text"
%token CREATE           "create"
%token TABLE            "table"
%token NOT              "not"
%token NULL             "null"
%token PRIMARY          "primary"
%token KEY              "key"
%token COPY             "copy"
%token FROM             "from"
%token DELIMITER        "delimiter"
%token SELECT           "select"
%token WHERE            "where"
%token AND              "and"
%token ASTERISK         "asterisk"
%token DOT              "dot"
%token EQ               "equal"
%token NEQ              "not_equal"
%token LT               "less"
%token LTE              "less_equal"
%token GT               "greater"
%token GTE              "greater_equal"
%token LP               "left_parenthesis"
%token RP               "right_parenthesis"
%token PLUS             "plus"
%token MINUS            "minus"
%token SEMICOLON        "semicolon"
%token COMMA            "comma"
%token EOF 0            "eof"
// ---------------------------------------------------------------------------------------------------
%type <std::vector<std::unique_ptr<imlab::parser::AST>>> StmtBlock
%type <std::unique_ptr<imlab::parser::AST>> Stmt
%type <std::unique_ptr<imlab::parser::CopyTable>> CopyStmt
%type <imlab::parser::Table> TableDef
%type <imlab::Type> ColumnType
%type <imlab::parser::Column> ColumnDef
%type <std::vector<imlab::parser::Column>> ColumnList
%type <std::vector<std::string>> PKeyNameList
%type <std::unique_ptr<imlab::parser::CreateTable>> CreateTableStmt
%type <std::unique_ptr<imlab::parser::Query>> QueryStmt
%type <std::vector<std::unique_ptr<imlab::parser::TableRef>>> Tables
%type <std::unique_ptr<imlab::parser::TableRef>> Table
%type <std::vector<std::unique_ptr<imlab::parser::ColId>>> Targets
%type <std::unique_ptr<imlab::parser::ColId>> Target
%type <std::vector<std::unique_ptr<imlab::parser::BinaryExpression>>> Conditions
%type <std::unique_ptr<imlab::parser::BinaryExpression>> Condition
%type <std::vector<std::unique_ptr<imlab::parser::AST>>> OptTargets
%type <std::vector<std::unique_ptr<imlab::parser::BinaryExpression>>> OptConditions
%type <std::string> OptDelimiter
%type <imlab::parser::BinaryExpression::SubType> Operator
%type <std::unique_ptr<imlab::parser::Literal>> Literal
// ---------------------------------------------------------------------------------------------------
%%
%start Start;

Start:
    StmtBlock EOF     { sc.registerAST(std::move($1)); }
;


StmtBlock:
    StmtBlock Stmt              { $1.push_back(std::move($2)); std::swap($$, $1);}
 |  Stmt                       { $$ = std::vector<std::unique_ptr<imlab::parser::AST>> {}; $$.push_back(std::move($1));}
 |  %empty                      { $$ = std::vector<std::unique_ptr<imlab::parser::AST>> {};}
    ;

Stmt:
    CreateTableStmt SEMICOLON   { $$ = std::move($1); }
 |  CopyStmt SEMICOLON          { $$ = std::move($1); }
 |  QueryStmt SEMICOLON         { $$ = std::move($1); }
    ;

QueryStmt:
    SELECT OptTargets FROM Tables OptConditions
    {
        auto targets  = std::move($2);
        auto from     = move_to_ast_vec($4);
        auto where    = move_to_ast_vec($5);
        $$ = std::make_unique<imlab::parser::Query>(std::move(targets),
                                                    std::move(from),
                                                    std::move(where));
    }
;

OptTargets:
    ASTERISK    { $$ = std::vector<std::unique_ptr<imlab::parser::AST>> {}; }
 |  Targets     { $$ = move_to_ast_vec($1); }
;

Targets:
    Targets COMMA Target        { $1.push_back(std::move($3)); std::swap($$, $1); }
 |  Target                      { $$ = std::vector<std::unique_ptr<imlab::parser::ColId>> {}; $$.push_back(std::move($1)); }
    ;

Target:
    IDENTIFIER DOT IDENTIFIER   { $$ = std::make_unique<imlab::parser::ColId>($1, $3); }
 |  IDENTIFIER                  { $$ = std::make_unique<imlab::parser::ColId>("", $1); }
    ;

Tables:
    Tables COMMA Table          { $1.push_back(std::move($3)); std::swap($$, $1); }
 |  Table                       { $$ = std::vector<std::unique_ptr<imlab::parser::TableRef>> {}; $$.push_back(std::move($1)); }
    ;

Table:
    IDENTIFIER                  { $$ = std::make_unique<imlab::parser::TableRef>($1, ""); }
 |  IDENTIFIER IDENTIFIER       { $$ = std::make_unique<imlab::parser::TableRef>($1, $2); }
 |  LP QueryStmt RP             { $$ = std::make_unique<imlab::parser::SubQueryRef>(std::move($2), ""); }
 |  LP QueryStmt RP IDENTIFIER  { $$ = std::make_unique<imlab::parser::SubQueryRef>(std::move($2), $4); }
    ;

OptConditions:
    WHERE Conditions    { std::swap($$, $2); }
 |  %empty              { $$ = std::vector<std::unique_ptr<imlab::parser::BinaryExpression>> {}; }
;

Conditions:
    Conditions AND Condition    { $1.push_back(std::move($3)); std::swap($$, $1); }
 |  Condition                   { $$ = std::vector<std::unique_ptr<imlab::parser::BinaryExpression>> {}; $$.push_back(std::move($1)); }
    ;

Condition:
    Target Operator Literal           { $$ = std::make_unique<imlab::parser::BinaryExpression>($2, std::move($1), std::move($3)); }
 |  Target Operator Target            { $$ = std::make_unique<imlab::parser::BinaryExpression>($2, std::move($1), std::move($3)); }
    ;

Literal:
    S_LITERAL                   { $$ = std::make_unique<imlab::parser::Literal>($1, imlab::parser::Literal::Text); }
 |  INTEGER_VALUE               { $$ = std::make_unique<imlab::parser::Literal>(std::to_string($1), imlab::parser::Literal::Integer); }
 |  NUMERIC_VALUE               { $$ = std::make_unique<imlab::parser::Literal>($1, imlab::parser::Literal::Numeric); }
    ;

Operator:
    EQ                          { $$ = imlab::parser::BinaryExpression::SubType::EQ; }
 |  NEQ                         { $$ = imlab::parser::BinaryExpression::SubType::NEQ; }
 |  LT                          { $$ = imlab::parser::BinaryExpression::SubType::LT; }
 |  LTE                         { $$ = imlab::parser::BinaryExpression::SubType::LTE; }
 |  GT                          { $$ = imlab::parser::BinaryExpression::SubType::GT; }
 |  GTE                         { $$ = imlab::parser::BinaryExpression::SubType::GTE; }
    ;

CopyStmt:
    COPY IDENTIFIER FROM S_LITERAL OptDelimiter
                { $$ = std::make_unique<imlab::parser::CopyTable>($2, $4, $5); }
;

OptDelimiter:
    DELIMITER S_LITERAL { $$ = $2; }
 |  %empty              { $$ = std::string("|"); }
;

CreateTableStmt:
    CREATE TABLE TableDef       { $$ = std::make_unique<imlab::parser::CreateTable>(std::move($3)); }
    ;

TableDef:
    IDENTIFIER LP RP            {imlab::parser::Table t; t.id = $1; $$ = std::move(t); }
 |  IDENTIFIER LP ColumnList RP {imlab::parser::Table t; t.id = $1; t.columns = std::move($3); $$ = std::move(t); }
 |  IDENTIFIER LP ColumnList COMMA PRIMARY KEY LP PKeyNameList RP RP
                                {
                                    imlab::parser::Table t;
                                    t.id = $1;
                                    t.columns = std::move($3);
                                    for (const auto &pk_name : $8) {
                                        bool found = false;
                                        for (auto &col : t.columns) {
                                            if (col.id == pk_name) {
                                                t.primary_key.push_back(col);
                                                found = true;
                                                break;
                                            }
                                        }
                                        if (!found) {
                                            sc.Error(@8.begin.line, @8.begin.column, "Primary key column '" + pk_name + "' not found in table definition.");
                                        }
                                    }
                                    $$ = std::move(t);
                                }
    ;

ColumnList:
    ColumnList COMMA ColumnDef  { $1.push_back(std::move($3)); std::swap($$, $1); }
 |  ColumnDef                   { $$ = std::vector<imlab::parser::Column> {}; $$.push_back(std::move($1)); }
    ;

ColumnDef:
    IDENTIFIER ColumnType NOT NULL  { imlab::parser::Column col; col.id = $1; col.type = $2; $$ = std::move(col); }
    ;

ColumnType:
    BOOL                        { $$ = imlab::Type::Bool(); }
 |  INTEGER                     { $$ = imlab::Type::Integer(); }
 |  TIMESTAMP                   { $$ = imlab::Type::Timestamp(); }
 |  NUMERIC LP INTEGER_VALUE COMMA INTEGER_VALUE RP
                                { $$ = imlab::Type::Numeric($3, $5); }
 |  CHAR LP INTEGER_VALUE RP    { $$ = imlab::Type::Char($3); }
 |  VARCHAR LP INTEGER_VALUE RP { $$ = imlab::Type::Varchar($3); }
 |  TEXT                        { $$ = imlab::Type::Text(); }
    ;

PKeyNameList:
    PKeyNameList COMMA IDENTIFIER    { $1.push_back($3); std::swap($$, $1); }
 |  IDENTIFIER                      { $$ = std::vector<std::string> {}; $$.push_back($1); }
    ;

%%
// ---------------------------------------------------------------------------------------------------
// Define error function
void imlab::parser::Parser::error(const location_type& l, const std::string& m) {
    sc.Error(l.begin.line, l.begin.column, m);
}
// ---------------------------------------------------------------------------------------------------

