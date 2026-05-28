//---------------------------------------------------------------------------------------------------
// IMLAB
//---------------------------------------------------------------------------------------------------
#include "imlab/parser/ParseContext.h"
#include "fmt/format.h"
#include "imlab/infra/Defer.h"
#include "imlab/parser/gen/parser.h"
#include <iostream>
#include <memory>
#include <string>
#include <unordered_set>
//---------------------------------------------------------------------------------------------------
namespace imlab::parser {
//---------------------------------------------------------------------------------------------------
// Constructor
ParseContext::ParseContext(bool trace_scanning, bool trace_parsing) : trace_scanning_(trace_scanning),
                                                                      trace_parsing_(trace_parsing) {}
//---------------------------------------------------------------------------------------------------
// Destructor
ParseContext::~ParseContext() = default;
//---------------------------------------------------------------------------------------------------
// Parse a string
std::vector<const AST*> ParseContext::Parse(std::istream& in) {
    parseTrees.clear();

    beginScan(in);
    // make sure that endScan is called even if an exception is thrown
    Defer d([&]() { endScan(); });
    imlab::parser::Parser parser(*this);
    parser.set_debug_level(trace_parsing_);
    parser.parse();

    std::vector<const AST*> result;
    result.reserve(parseTrees.size());
    for (auto &ptr : parseTrees) {
        result.push_back(ptr.get());
    }
    return result;
}
//---------------------------------------------------------------------------------------------------
// Yield an error
void ParseContext::Error(const std::string& m) {
    throw imlab::RuntimeException(m);
}
//---------------------------------------------------------------------------------------------------
// Yield an error
void ParseContext::Error(uint32_t line, uint32_t column, const std::string& err) {
    throw imlab::RuntimeException(fmt::format("[ l={0} c={1} ] {2}", line, column, err));
}
//---------------------------------------------------------------------------------------------------
// Register the parsed asts
void ParseContext::registerAST(std::vector<std::unique_ptr<AST>>&& trees) {
    parseTrees = std::move(trees);
}
//---------------------------------------------------------------------------------------------------
} // namespace imlab::parser
//---------------------------------------------------------------------------------------------------