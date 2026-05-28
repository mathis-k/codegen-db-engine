//---------------------------------------------------------------------------
#include "imlab/algebra/TableScan.h"
#include "imlab/algebra/Operator.h"
#include <fmt/core.h>

#include "imlab/infra/Helper.h"

//---------------------------------------------------------------------------
namespace imlab::algebra {
    //---------------------------------------------------------------------------
    TableScan::TableScan(std::string table, unsigned int id) : Operator(), table_(table), id(id) {
    }

    //---------------------------------------------------------------------------
    std::set<const IU *> TableScan::collectIUs() {
        std::set<const IU *> result;
        for (auto &iu: registeredIUs) {
            result.insert(&iu);
        }
        return result;
    }

    //---------------------------------------------------------------------------
    void TableScan::prepare(const std::set<const IU *> &required, Operator *consumer) {
        this->consumer = consumer;
        this->requiredIUs.clear();

        for (auto &iu: registeredIUs) {
            if (required.contains(&iu)) {
                this->requiredIUs.insert(&iu);
            }
        }
    }

    //---------------------------------------------------------------------------
    void TableScan::produce(std::ostream &code) {
        code << "// " << helper::makeSourceCodeLocation() << "\n";

        code << fmt::format("const auto& table_{} = db.getTable(\"{}\").rows;\n\n", id, table_);

        std::string rangeName = helper::getUniqueName(fmt::format("{}_{}_range", table_, id));
        code << fmt::format("tbb::parallel_for(\n");
        code << fmt::format("tbb::blocked_range<size_t>(0, table_{}.size()),\n", id);
        code << fmt::format("[&](const tbb::blocked_range<size_t>& {}) {{\n", rangeName);
        code << fmt::format("for(size_t i_{0} = {1}.begin(); i_{0} < {1}.end(); ++i_{0}) {{\n", id, rangeName);
        code << fmt::format("const auto& tuple_{0} = table_{0}[i_{0}];\n\n", id);

        for (const auto *iu: requiredIUs) {
            code << fmt::format("auto iu_0x{addr:x} = tuple_{id}[{idx}]; // {name}\n",
                                fmt::arg("addr", reinterpret_cast<uintptr_t>(iu)),
                                fmt::arg("id", id),
                                fmt::arg("idx", iu->index),
                                fmt::arg("name", iu->column));
        }
        code << "\n";

        if (consumer) consumer->consume(code, this);

        code << "}\n";
        code << "}\n";
        code << ");\n";
    }

    //---------------------------------------------------------------------------
    void TableScan::optimize(std::unique_ptr<Operator>& thisRef, imlab::OptimizerPass pass) {}
    //---------------------------------------------------------------------------
} // namespace imlab::algebra
// ---------------------------------------------------------------------------
