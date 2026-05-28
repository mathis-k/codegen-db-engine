//---------------------------------------------------------------------------
// IMLAB
//---------------------------------------------------------------------------
#ifndef IMLAB_ALGEBRA_OPERATOR_H
#define IMLAB_ALGEBRA_OPERATOR_H
//---------------------------------------------------------------------------
#include "imlab/algebra/IU.h"
#include "imlab/optimizer/OptimizerPass.h"
#include <memory>
#include <set>
//---------------------------------------------------------------------------
namespace imlab::algebra {
//---------------------------------------------------------------------------
class IU;
//---------------------------------------------------------------------------
class Operator {
    public:
    enum class OperatorType : unsigned {
        InnerJoin,
        Print,
        Select,
        TableScan,
    };
    enum class OperatorCategory : unsigned {
        Unary,
        Binary,
        Scan,
    };

    /// Consumer
    Operator* consumer;
    /// The required ius
    std::set<const IU*> requiredIUs;

    /// Constructor
    Operator() = default;
    /// Destructor
    virtual ~Operator() = default;

    /// Collect all IUs produced by the operator
    virtual std::set<const IU*> collectIUs() = 0;

    /// Prepare the operator
    virtual void prepare(const std::set<const IU*>& required, Operator* parent) = 0;
    /// Produce tuple
    virtual void produce(std::ostream& code) = 0;
    /// Consume tuple
    virtual void consume(std::ostream& code, const Operator* child) = 0;

    /// Get the operator type
    virtual OperatorType getOperatorType() const = 0;
    /// Get the operator category
    virtual OperatorCategory getOperatorCategory() const = 0;

    /// Perform optimization
    virtual void optimize(std::unique_ptr<Operator>& thisRef, imlab::OptimizerPass pass) = 0;
};
//---------------------------------------------------------------------------
class UnaryOperator : public Operator {
    public:
    /// Constructor
    explicit UnaryOperator(std::unique_ptr<Operator> input) : Operator(), input(std::move(input)) {}
    /// Destructor
    ~UnaryOperator() override = default;

    /// Get input ptr
    Operator* getInput() const { return input.get(); }
    /// Release the input operator
    std::unique_ptr<Operator> releaseInput() { return std::move(input); }
    /// Get reference to input operator
    std::unique_ptr<Operator>& getInputRef() { return input; }
    /// Set a new input operator
    void setInput(std::unique_ptr<Operator> in) { input = std::move(in); }

    /// Get the operator category
    OperatorCategory getOperatorCategory() const override { return OperatorCategory::Unary; }

    protected:
    /// The input operator
    std::unique_ptr<Operator> input;
};
//---------------------------------------------------------------------------
class BinaryOperator : public Operator {
    public:
    /// Constructor
    BinaryOperator(std::unique_ptr<Operator> left, std::unique_ptr<Operator> right) : Operator(), left(std::move(left)), right(std::move(right)) {}
    /// Destructor
    ~BinaryOperator() override = default;

    /// Get the ptr to the left operator
    Operator* getLeft() const { return left.get(); }
    /// Get the ptr to the right operator
    Operator* getRight() const { return right.get(); }
    /// Release the left ptr
    std::unique_ptr<Operator> releaseLeft() { return std::move(left); }
    /// Release the right ptr
    std::unique_ptr<Operator> releaseRight() { return std::move(right); }
    /// Get reference to left operator
    std::unique_ptr<Operator>& getLeftRef() { return left; }
    /// Get reference to right operator
    std::unique_ptr<Operator>& getRightRef() { return right; }
    /// Set a new left operator
    void setLeft(std::unique_ptr<Operator> input) { left = std::move(input); }
    /// Set a new right operator
    void setRight(std::unique_ptr<Operator> input) { right = std::move(input); }

    /// Get the operator category
    OperatorCategory getOperatorCategory() const override { return OperatorCategory::Binary; }

    protected:
    /// The left operator
    std::unique_ptr<Operator> left;
    /// The right operator
    std::unique_ptr<Operator> right;
};
//---------------------------------------------------------------------------
} // namespace imlab::algebra
//---------------------------------------------------------------------------
#endif // IMLAB_ALGEBRA_OPERATOR_H
//---------------------------------------------------------------------------
