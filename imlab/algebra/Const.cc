//---------------------------------------------------------------------------
#include "imlab/algebra/Const.h"
#include <ostream>
#include <utility>
#include <fmt/format.h>

#include "imlab/infra/Helper.h"
#include "imlab/runtime/RuntimeException.h"

//---------------------------------------------------------------------------
namespace imlab::algebra {
    //---------------------------------------------------------------------------
    Const::Const(std::string constant, Type type) : type(type), constant(std::move(constant)) {
    }

    //---------------------------------------------------------------------------
    std::set<const IU *> Const::collectIUs() const {
        return {};
    }

    //---------------------------------------------------------------------------
    void Const::produce(std::ostream &out) const {
        out << "// " << helper::makeSourceCodeLocation() << "\n";
        std::string typeExpr;
        switch (type.getClass()) {
            case Type::kBool: typeExpr = "Type::Bool()";
                break;
            case Type::kInteger: typeExpr = "Type::Integer()";
                break;
            case Type::kNumeric: typeExpr = fmt::format("Type::Numeric({}, {})", type.getPrecision(), type.getScale());
                break;
            case Type::kChar: typeExpr = fmt::format("Type::Char({})", type.getLength());
                break;
            case Type::kVarchar: typeExpr = fmt::format("Type::Varchar({})", type.getLength());
                break;
            case Type::kText: typeExpr = "Type::Text()";
                break;
            case Type::kTimestamp: typeExpr = "Type::Timestamp()";
                break;
            default:
                throw RuntimeException("Unsupported literal type in Const::produce");
        }
        std::string escaped;
        for (const char c: constant) {
            if (c == '"' || c == '\\') escaped += '\\';
            escaped += c;
        }

        out << fmt::format("auto {} = Register::fromString({}, \"{}\");\n", getExpressionName(), typeExpr, escaped);
        out << "\n";
    }

    //---------------------------------------------------------------------------
} // namespace imlab::algebra
//---------------------------------------------------------------------------
