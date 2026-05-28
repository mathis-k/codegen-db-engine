//---------------------------------------------------------------------------
// IMLAB
//---------------------------------------------------------------------------
#ifndef IMLAB_ALGEBRA_INNERJOIN_H
#define IMLAB_ALGEBRA_INNERJOIN_H
//---------------------------------------------------------------------------
#include "imlab/algebra/Expression.h"
#include "imlab/algebra/IU.h"
#include "imlab/algebra/Operator.h"
#include <memory>

#include "imlab/infra/Register.h"

//---------------------------------------------------------------------------
namespace imlab::algebra {
    //---------------------------------------------------------------------------
    class InnerJoin final : public BinaryOperator {
    public:
        /// Constructor
        InnerJoin(std::unique_ptr<Operator> left, std::unique_ptr<Operator> right,
                  std::unique_ptr<algebra::Expression> condition);

        /// Destructor
        ~InnerJoin() override = default;

        /// Collect all IUs produced by the operator
        std::set<const IU *> collectIUs() override;

        /// Prepare the operator
        void prepare(const std::set<const IU *> &required, Operator *consumer) override;

        /// Produce tuple
        void produce(std::ostream &code) override;

        /// Consume tuple
        void consume(std::ostream &code, const Operator *child) override;

    /// Get the operator type
    OperatorType getOperatorType() const override { return OperatorType::InnerJoin; }

    /// Perform optimization
    void optimize(std::unique_ptr<Operator>& thisRef, imlab::OptimizerPass pass) override;

    public:
        /// Condition
        std::unique_ptr<algebra::Expression> condition;
        std::string hashTableName;
        std::string buildTupleStructName;
        std::set<const IU*> leftRequiredIUs;
        std::set<const IU*> rightRequiredIUs;
    };

    //---------------------------------------------------------------------------
} // namespace imlab::algebra
//---------------------------------------------------------------------------
#endif // IMLAB_ALGEBRA_INNERJOIN_H
//---------------------------------------------------------------------------
