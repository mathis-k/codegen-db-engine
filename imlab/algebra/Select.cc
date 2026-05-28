//---------------------------------------------------------------------------
#include "imlab/algebra/Select.h"
#include <set>
#include <fmt/format.h>

#include "InnerJoin.h"
#include "imlab/infra/Helper.h"
//---------------------------------------------------------------------------
using namespace std;

//---------------------------------------------------------------------------
namespace imlab::algebra {
    //---------------------------------------------------------------------------
    Select::Select(unique_ptr<Operator> child, unique_ptr<algebra::Expression> expression) : UnaryOperator(
            std::move(child)), expression(std::move(expression)) {
    }

    //---------------------------------------------------------------------------
    std::set<const IU *> Select::collectIUs() {
        return input->collectIUs();
    }

    //---------------------------------------------------------------------------
    void Select::prepare(const std::set<const IU *> &required, Operator *consumer) {
        this->consumer = consumer;
        this->requiredIUs = required;
        input->prepare(required, this);
    }

    //---------------------------------------------------------------------------
    void Select::produce(std::ostream &code) {
        input->produce(code);
    }

    //---------------------------------------------------------------------------
    void Select::consume(std::ostream &code, const Operator *child) {
        expression->produce(code);


        code << "// " << helper::makeSourceCodeLocation() << "\n";
        code << fmt::format("if ({}) {{\n", expression->getExpressionName());

        if (consumer) {
            consumer->consume(code, this);
        }

        code << "}\n";
    }

    //---------------------------------------------------------------------------
    std::function<void()> Select::pushdown(std::unique_ptr<Operator> &thisRef) {
        auto myIUs = expression->collectIUs();

        Operator *current = input.get();
        std::unique_ptr<Operator> *currentPtr = &input;

        bool hasMoved = false;

        while (current) {
            OperatorType opType = current->getOperatorType();

            if (opType == OperatorType::TableScan) {
                if (hasMoved) {
                    return [this, &thisRef, currentPtr]() {
                        auto newSelect = std::make_unique<Select>(std::move(*currentPtr), std::move(expression));
                        *currentPtr = std::move(newSelect);
                        thisRef = std::move(input);
                    };
                }
                return []() {
                };
            }

            if (current->getOperatorCategory() == OperatorCategory::Unary) {
                auto *unary = dynamic_cast<UnaryOperator *>(current);
                auto childIUs = unary->getInput()->collectIUs();

                if (std::includes(childIUs.begin(), childIUs.end(), myIUs.begin(), myIUs.end())) {
                    currentPtr = &(unary->getInputRef());
                    current = unary->getInput();
                    hasMoved = true;
                    continue;
                } else {
                    return []() {
                    };
                }
            }

            if (current->getOperatorCategory() == OperatorCategory::Binary) {
                auto *binary = dynamic_cast<BinaryOperator *>(current);
                auto leftIUs = binary->getLeft()->collectIUs();
                auto rightIUs = binary->getRight()->collectIUs();

                bool canGoLeft = std::includes(leftIUs.begin(), leftIUs.end(), myIUs.begin(), myIUs.end());
                bool canGoRight = std::includes(rightIUs.begin(), rightIUs.end(), myIUs.begin(), myIUs.end());

                if (canGoLeft && !canGoRight) {
                    currentPtr = &(binary->getLeftRef());
                    current = binary->getLeft();
                    hasMoved = true;
                    continue;
                }
                if (canGoRight && !canGoLeft) {
                    currentPtr = &(binary->getRightRef());
                    current = binary->getRight();
                    hasMoved = true;
                    continue;
                }
                if (auto *join = dynamic_cast<InnerJoin *>(current)) {
                    if (!join->condition && expression->getExpressionType() == Expression::ExpressionType::Binary) {
                        return [this, &thisRef, join]() {
                            join->condition = std::move(expression);
                            thisRef = std::move(input);
                        };
                    }
                }
                return []() {
                };
            }

            break;
        }
        return []() {
        };
    }

    void Select::optimize(std::unique_ptr<Operator> &thisRef, imlab::OptimizerPass pass) {
        input->optimize(input, pass);

        if (pass == OptimizerPass::PredicatePushdown) {
            pushdown(thisRef)();
        }
    }

    //---------------------------------------------------------------------------
} // namespace imlab::algebra
//---------------------------------------------------------------------------
