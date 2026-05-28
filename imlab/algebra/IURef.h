//---------------------------------------------------------------------------
// IMLAB
//---------------------------------------------------------------------------
#ifndef IMLAB_ALGEBRA_IUREF_H
#define IMLAB_ALGEBRA_IUREF_H
//---------------------------------------------------------------------------
#include "imlab/algebra/Expression.h"
#include "imlab/algebra/IU.h"
//---------------------------------------------------------------------------
namespace imlab::algebra {
//---------------------------------------------------------------------------
struct IU;
//---------------------------------------------------------------------------
class IURef final : public Expression {
    public:
    /// Constructor
    explicit IURef(const IU* iu);
    /// Destructor
    ~IURef() override = default;

    /// Get the type of the expression
    ExpressionType getExpressionType() const override { return Expression::ExpressionType::IURef; }
    /// Get the type
    Type getType() const override {
        assert(iu);
        return iu->type;
    }

    /// Collect the ius for the expression
    std::set<const IU*> collectIUs() const override;
    /// Generate code
    void produce(std::ostream& out) const override;

    /// The iu
    const IU* iu;
};
//---------------------------------------------------------------------------
} // namespace imlab::algebra
//---------------------------------------------------------------------------
#endif //IMLAB_ALGEBRA_IUREF_H
