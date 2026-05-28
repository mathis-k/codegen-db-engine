//---------------------------------------------------------------------------
#include "imlab/algebra/BinaryExpression.h"

#include <fmt/format.h>

#include "imlab/infra/Helper.h"
#include "imlab/types/Bool.h"
//---------------------------------------------------------------------------
using namespace std;
//---------------------------------------------------------------------------
namespace imlab::algebra {
//---------------------------------------------------------------------------
BinaryExpression::BinaryExpression(Op op, unique_ptr<Expression>&& left, unique_ptr<Expression>&& right) : Expression(), left(std::move(left)), right(std::move(right)), op(op) {}
//---------------------------------------------------------------------------
Type BinaryExpression::getType() const {
    return Type::Bool();
}
//---------------------------------------------------------------------------
std::set<const IU*> BinaryExpression::collectIUs() const {
    auto l = left->collectIUs();
    auto r = right->collectIUs();
    l.insert(r.begin(), r.end());
    return l;
}
//---------------------------------------------------------------------------
void BinaryExpression::produce(ostream& out) const {
    left->produce(out);
    right->produce(out);

    auto leftName = left->getExpressionName();
    auto rightName = right->getExpressionName();
    auto name = getExpressionName();

    string opStr;
    switch (op) {
        case Equal:         opStr = "=="; break;
        case NotEqual:      opStr = "!="; break;
        case LessThan:      opStr = "<";  break;
        case LessEqual:     opStr = "<="; break;
        case GreaterThan:   opStr = ">";  break;
        case GreaterEqual:  opStr = ">="; break;
    }


    out << "// " << helper::makeSourceCodeLocation() << "\n";
    out << fmt::format("auto {} = ({} {} {});\n",name, leftName, opStr, rightName);
}
//---------------------------------------------------------------------------
} // namespace imlab::algebra
//---------------------------------------------------------------------------
