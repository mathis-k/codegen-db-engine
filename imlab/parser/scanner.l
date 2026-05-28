%{
// ---------------------------------------------------------------------------------------------------
// IMLAB
// ---------------------------------------------------------------------------------------------------
%}

%{
// ---------------------------------------------------------------------------------------------------
// Header
// ---------------------------------------------------------------------------------------------------
#include <cerrno>
#include <climits>
#include <cstdlib>
#include <string>
#include <istream>
#include "imlab/parser/ParseContext.h"
#include "imlab/parser/AST.h"
#include "./parser.h"

namespace imlab {
namespace parser {

// The location of the current token
extern imlab::parser::location loc;
// The input stream of the scanner
extern std::istream *in;

}  // namespace parser
}  // namespace imlab

using namespace imlab::parser;

// Work around an incompatibility in flex (at least versions
// 2.5.31 through 2.5.33): it generates code that does
// not conform to C89.  See Debian bug 333231
// <http://bugs.debian.org/cgi-bin/bugreport.cgi?bug=333231>.
#undef yywrap
#define yywrap() 1

// Declare the yylex function
#define YY_DECL Parser::symbol_type yylex(ParseContext& sc)
// Configure the scanner to use istreams
#define YY_INPUT(buffer, result, max_size)  \
    result = 0; \
    while (true) { \
        int c = in->get(); \
        if (in->eof()) break; \
        buffer[result++] = c; \
        if (result == max_size || c == '\n') break; \
    }
#if __cplusplus > 199711L
    #define register      // Deprecated in C++11.
#endif  // #if __cplusplus > 199711L
%}

%{
// ---------------------------------------------------------------------------------------------------
// Options
// ---------------------------------------------------------------------------------------------------
%}
%{
// noyywrap:    Disable yywrap (EOF == end of parsing)
// nounput:     Disable manipulation of input stream
// noinput:     Disable explicit fetch of the next character
// batch:       Scanner in batch-mode (vs. interactive)
// debug:       Write debug info to stderr
// caseless:    Case-insensitive pattern matching
%}
%option noyywrap
%option nounput
%option noinput
%option batch
%option debug
%option caseless

%{
// Code run each time a token is matched.
// We just update the location of the token.
#define YY_USER_ACTION  { loc.columns(yyleng); }
%}

%%

%{
// Code runs each time yylex is called.
// Set the beginning of the token to the end of the previous token.
loc.step ();
%}

[ \t]+              { loc.step(); }
"\n"                { loc.lines (yyleng); loc.step (); }
";"                 { return Parser::make_SEMICOLON(loc); }
","                 { return Parser::make_COMMA(loc); }
"("                 { return Parser::make_LP(loc); }
")"                 { return Parser::make_RP(loc); }
"*"                 { return Parser::make_ASTERISK(loc); }
"="                 { return Parser::make_EQ(loc); }
"!="                { return Parser::make_NEQ(loc); }
"<"                 { return Parser::make_LT(loc); }
"<="                { return Parser::make_LTE(loc); }
">"                 { return Parser::make_GT(loc); }
">="                { return Parser::make_GTE(loc); }
"+"                 { return Parser::make_PLUS(loc); }
"-"                 { return Parser::make_MINUS(loc); }
"select"            { return Parser::make_SELECT(loc); }
"where"             { return Parser::make_WHERE(loc); }
"and"               { return Parser::make_AND(loc); }
"bool"              { return Parser::make_BOOL(loc); }
"integer"           { return Parser::make_INTEGER(loc); }
"timestamp"         { return Parser::make_TIMESTAMP(loc); }
"numeric"           { return Parser::make_NUMERIC(loc); }
"char"              { return Parser::make_CHAR(loc); }
"varchar"           { return Parser::make_VARCHAR(loc); }
"text"              { return Parser::make_TEXT(loc); }
"create"            { return Parser::make_CREATE(loc); }
"table"             { return Parser::make_TABLE(loc); }
"not"               { return Parser::make_NOT(loc); }
"null"              { return Parser::make_NULL(loc); }
"primary"           { return Parser::make_PRIMARY(loc); }
"key"               { return Parser::make_KEY(loc); }
"copy"              { return Parser::make_COPY(loc); }
"from"              { return Parser::make_FROM(loc); }
"delimiter"         { return Parser::make_DELIMITER(loc); }
[a-z][a-z0-9_]*     { return Parser::make_IDENTIFIER(yytext, loc); }
\.                  { return Parser::make_DOT(loc); }
\'(\\\'|[^\'])*\'   {
                        std::string literal(yytext);
                        if (literal.size() >= 2 && literal.front() == '\'' && literal.back() == '\'') {
                            literal = literal.substr(1, literal.size() - 2);
                        }
                        return Parser::make_S_LITERAL(literal, loc);
                    }

[0-9]+              {
                        errno = 0;
                        uint32_t value = std::stoul(yytext);
                        if (errno == ERANGE) {
                            sc.Error(loc.begin.line, loc.begin.column, "integer out of range");
                        }
                        return Parser::make_INTEGER_VALUE(value, loc);
                    }
[0-9]+\.[0-9]+      { return Parser::make_NUMERIC_VALUE(yytext, loc); }
<<EOF>>             { return Parser::make_EOF(loc); }
.                   { sc.Error(loc.begin.line, loc.begin.column, "invalid character"); }

%%

// ---------------------------------------------------------------------------------------------------
// Code  [0-9][.]?[a-z0-9_]*     { return Parser::make_IDENTIFIERSELECT(yytext, loc); }
// ---------------------------------------------------------------------------------------------------

// The input stream
imlab::parser::location imlab::parser::loc;
// The input stream of the scanner
std::istream *imlab::parser::in = nullptr;

// Begin a scan
void imlab::parser::ParseContext::beginScan(std::istream &is) {
    yy_init_globals();
    yy_flex_debug = trace_scanning_;
    in = &is;
}

// End a scan
void imlab::parser::ParseContext::endScan() {
    yylex_destroy();
    in = nullptr;
}

