//---------------------------------------------------------------------------
// IMLAB
//---------------------------------------------------------------------------
#ifndef IMLAB_ALGEBRA_COMPARE_H
#define IMLAB_ALGEBRA_COMPARE_H
//---------------------------------------------------------------------------
#include "imlab/algebra/Expression.h"
#include <memory>
#include <set>
//---------------------------------------------------------------------------
namespace imlab::algebra {
//---------------------------------------------------------------------------
struct IU;
//---------------------------------------------------------------------------
class BinaryExpression final : public Expression {
    public:
    enum Op : unsigned { Equal,NotEqual,LessThan,LessEqual,GreaterThan,GreaterEqual };

    /// The children
    std::unique_ptr<Expression> left, right;
    /// The direction
    Op op;

    public:
    /// Constructor
    BinaryExpression(Op direction, std::unique_ptr<Expression>&& left, std::unique_ptr<Expression>&& right);
    /// Destructor
    ~BinaryExpression() = default;

    /// Get the direction
    Op getOp() const { return op; }

    /// Get the type of the expression
    ExpressionType getExpressionType() const override { return Expression::ExpressionType::Binary; }
    /// Get the type
    Type getType() const override;

    /// Collect the ius for the expression
    std::set<const IU*> collectIUs() const override;
    /// Generate code
    void produce(std::ostream& out) const override;
};
//---------------------------------------------------------------------------
} // namespace imlab::algebra
//---------------------------------------------------------------------------
#endif //IMLAB_ALGEBRA_COMPARE_H
