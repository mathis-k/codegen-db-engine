//---------------------------------------------------------------------------
// IMLAB
//---------------------------------------------------------------------------
#ifndef IMLAB_ALGEBRA_CONST_H
#define IMLAB_ALGEBRA_CONST_H
//---------------------------------------------------------------------------
#include "imlab/algebra/Expression.h"
#include "imlab/infra/Types.h"
//---------------------------------------------------------------------------
namespace imlab::algebra {
//---------------------------------------------------------------------------
class Const final : public Expression {
    public:
    /// Constructor
    explicit Const(std::string constant, Type type);
    /// Destructor
    ~Const() override = default;

    /// Get the expression type
    ExpressionType getExpressionType() const override { return Expression::ExpressionType::Const; }
    /// Get the type
    Type getType() const override { return type; }

    /// Collect the ius for the expression
    std::set<const IU*> collectIUs() const override;
    /// Generate code
    void produce(std::ostream& out) const override;

    private:
    /// Type
    Type type;
    /// Constant
    std::string constant;
};
//---------------------------------------------------------------------------
} // namespace imlab::algebra
//---------------------------------------------------------------------------
#endif //IMLAB_ALGEBRA_CONST_H
