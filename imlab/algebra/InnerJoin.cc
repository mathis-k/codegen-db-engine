//---------------------------------------------------------------------------
#include "imlab/algebra/InnerJoin.h"

#include <fmt/format.h>

#include "BinaryExpression.h"
#include "IURef.h"
#include "imlab/infra/Helper.h"

//---------------------------------------------------------------------------
namespace imlab::algebra {
    //---------------------------------------------------------------------------
    InnerJoin::InnerJoin(std::unique_ptr<Operator> left, std::unique_ptr<Operator> right,
                         std::unique_ptr<algebra::Expression> condition) : BinaryOperator(std::move(left),
                                                                               std::move(right)),
                                                                           condition(std::move(condition)) {
    }

    //---------------------------------------------------------------------------
    std::set<const IU *> InnerJoin::collectIUs() {
        std::set<const IU *> result = left->collectIUs();
        const auto rightIUs = right->collectIUs();
        result.insert(rightIUs.begin(), rightIUs.end());
        return result;
    }

    //---------------------------------------------------------------------------
    void InnerJoin::prepare(const std::set<const IU *> &required, Operator *consumer) {
        this->consumer = consumer;

        std::set<const IU *> leftRequired, rightRequired;
        for (const IU *iu: required) {
            if (left->collectIUs().contains(iu)) {
                leftRequired.insert(iu);
                leftRequiredIUs.insert(iu);
            } else if (right->collectIUs().contains(iu)) {
                rightRequired.insert(iu);
                rightRequiredIUs.insert(iu);
            }
        }

        if (condition) {
            for (auto *iu: condition->collectIUs()) {
                if (left->collectIUs().contains(iu)) {
                    leftRequired.insert(iu);
                } else if (right->collectIUs().contains(iu)) {
                    rightRequired.insert(iu);
                }
            }
        }

        this->requiredIUs = required;

        left->prepare(leftRequired, this);
        right->prepare(rightRequired, this);
    }

    //---------------------------------------------------------------------------
    void InnerJoin::produce(std::ostream &code) {
        if (const auto con = dynamic_cast<BinaryExpression *>(condition.get());
            con && con->getOp() == BinaryExpression::Equal) {
            std::string structName = helper::getUniqueName("BuildTuple");
            buildTupleStructName = structName;

            code << fmt::format("struct {} {{\n", structName);
            for (const IU *iu: leftRequiredIUs) {
                code << fmt::format("    Register iu_0x{:x}; // {}\n", reinterpret_cast<uintptr_t>(iu), iu->column);
            }
            code << "};\n\n";

            hashTableName = helper::getUniqueName("ht_join");
            code << fmt::format("LazyMultiMap<Key<Register>, {}> {};\n\n", structName, hashTableName);

            left->produce(code);
            code << "\n";
            code << fmt::format("{}.finalize();\n\n", hashTableName);
            right->produce(code);
        } else {
            left->produce(code);
        }
    }

    //---------------------------------------------------------------------------
    //---------------------------------------------------------------------------
    void InnerJoin::consume(std::ostream &code, const Operator *child) {
        code << "// " << helper::makeSourceCodeLocation() << "\n";
        if (const auto con = dynamic_cast<BinaryExpression *>(condition.get());
            con && con->getOp() == BinaryExpression::Equal) {
            const auto leftIURef = dynamic_cast<IURef *>(con->left.get());
            const auto rightIURef = dynamic_cast<IURef *>(con->right.get());

            const IURef *leftJoinIU = nullptr;
            const IURef *rightJoinIU = nullptr;

            if (left->collectIUs().contains(leftIURef->iu)) {
                leftJoinIU = leftIURef;
                rightJoinIU = rightIURef;
            } else {
                leftJoinIU = rightIURef;
                rightJoinIU = leftIURef;
            }

            if (child == left.get()) {
                code << fmt::format("{} tuple{{", buildTupleStructName);
                size_t i = 0;

                for (const IU *iu: leftRequiredIUs) {
                    if (i > 0) code << ", ";
                    code << fmt::format("iu_0x{:x}", reinterpret_cast<uintptr_t>(iu));
                    ++i;
                }

                code << "};\n";

                std::string key = fmt::format("iu_0x{:x}", reinterpret_cast<uintptr_t>(leftJoinIU->iu));
                code << fmt::format("{}.insert(Key<Register>({}), tuple);", hashTableName, key);
            } else if (child == right.get()) {
                std::string key = fmt::format("iu_0x{:x}", reinterpret_cast<uintptr_t>(rightJoinIU->iu));

                std::string probeName = helper::getUniqueName("probe_range");
                std::string iterName = helper::getUniqueName("probe_iter");

                code << fmt::format("auto {} = {}.equal_range(Key<Register>({}));\n", probeName, hashTableName, key);
                code << fmt::format("for (auto {0} = {1}.first; {0} != {1}.second; ++{0}) {{\n", iterName, probeName);

                std::string matchedTupleName = helper::getUniqueName("matched_tuple");
                code << fmt::format("auto {} = {}->value;\n", matchedTupleName, iterName);

                for (const IU *iu: leftRequiredIUs) {
                    code << fmt::format("auto iu_0x{0:x} = {1}.iu_0x{0:x}; // {2}\n",
                                        reinterpret_cast<uintptr_t>(iu),
                                        matchedTupleName,
                                        iu->column);
                }
                code << "\n";

                consumer->consume(code, this);

                code << "}\n";
            }
        } else {
            if (child == left.get()) {
                right->produce(code);
            } else if (child == right.get()) {
                if (condition) {
                    const std::string condName = condition->getExpressionName();
                    condition->produce(code);
                    code << "if (" << condName << ") {\n";
                    consumer->consume(code, this);
                    code << "}\n";
                } else {
                    consumer->consume(code, this);
                }
            }
        }
    }

    //---------------------------------------------------------------------------

    //---------------------------------------------------------------------------
    void InnerJoin::optimize(std::unique_ptr<Operator> &thisRef, imlab::OptimizerPass pass) {
        left->optimize(left, pass);
        right->optimize(right, pass);

        if (pass == OptimizerPass::PredicatePushdown) {
        }
    }

    //---------------------------------------------------------------------------
} // namespace imlab::algebra
//---------------------------------------------------------------------------
