//---------------------------------------------------------------------------
// IMLAB
//---------------------------------------------------------------------------
#ifndef IMLAB_ALGEBRA_TABLESCAN_H
#define IMLAB_ALGEBRA_TABLESCAN_H
//---------------------------------------------------------------------------
#include "imlab/algebra/IU.h"
#include "imlab/algebra/Operator.h"
#include <vector>
#include <imlab/Database.h>

//---------------------------------------------------------------------------
namespace imlab::semana {
class SemanticAnalysis;
} // namespace imlab::semana
//---------------------------------------------------------------------------
namespace imlab::algebra {
//---------------------------------------------------------------------------
class TableScan final : public Operator {
    friend semana::SemanticAnalysis;

    protected:
    /// Table
    std::string table_;
    /// Id of this table scan
    unsigned id;

    /// IUs belonging to this TableScan
    std::vector<IU> registeredIUs;

    public:
    /// Constructor
    TableScan(std::string table, unsigned id);
    /// Destructor
    ~TableScan() override = default;

    std::vector<IU>& ius() { return registeredIUs; }

    /// Deleted copy operations
    TableScan(const TableScan&) = delete;
    TableScan& operator=(const TableScan&) = delete;
    /// Deleted move operations
    TableScan(TableScan&&) noexcept = delete;
    TableScan& operator=(TableScan&&) noexcept = delete;

    /// Collect all IUs produced by the operator
    std::set<const IU*> collectIUs() override;

    /// Prepare the operator
    void prepare(const std::set<const IU*>& required, Operator* consumer) override;
    /// Produce tuple
    void produce(std::ostream& code) override;
    /// Consume tuple
    void consume(std::ostream& code, const Operator* child) override {}

    /// Get the operator type
    OperatorType getOperatorType() const override { return OperatorType::TableScan; }
    /// Get the operator category
    OperatorCategory getOperatorCategory() const override { return OperatorCategory::Scan; }

    /// Perform optimization
    void optimize(std::unique_ptr<Operator>& thisRef, imlab::OptimizerPass pass) override;

};
//---------------------------------------------------------------------------
} // namespace imlab::algebra
//---------------------------------------------------------------------------
#endif // IMLAB_ALGEBRA_TABLESCAN_H
//---------------------------------------------------------------------------
