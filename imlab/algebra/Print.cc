//---------------------------------------------------------------------------
#include "imlab/algebra/Print.h"

#include <fmt/format.h>

#include "imlab/algebra/Expression.h"
#include "imlab/algebra/IU.h"
#include "imlab/algebra/Operator.h"
#include "imlab/infra/Helper.h"
//---------------------------------------------------------------------------
namespace imlab::algebra {
//---------------------------------------------------------------------------
Print::Print(std::unique_ptr<Operator> child, std::vector<Output> output) : UnaryOperator(std::move(child)), output(std::move(output)) {}
//---------------------------------------------------------------------------
std::set<const IU*> Print::collectIUs() {
    return input->collectIUs();
}
//---------------------------------------------------------------------------
void Print::prepare(const std::set<const IU*>& , Operator* ) {
    this->consumer = nullptr;

    std::set<const IU*> required;
    for (auto&[name, expr] : output) {
        auto exprIUs = expr->collectIUs();
        required.insert(exprIUs.begin(), exprIUs.end());
    }

    input->prepare(required, this);
}
//---------------------------------------------------------------------------
void Print::produce(std::ostream& code) {
    code << "// " << helper::makeSourceCodeLocation() << "\n";

    code << "out << \"";
    for (size_t i = 0; i < output.size(); ++i) {
        code << output[i].name;
        if (i + 1 < output.size()) code << ", ";
    }
    code << "\" << std::endl;\n\n";

    threadLocalBufferName = helper::getUniqueName("print_buffers");
    code << fmt::format("tbb::enumerable_thread_specific<std::ostringstream> {};\n\n", threadLocalBufferName);

    input->produce(code);


    code << fmt::format("uint32_t total_rows = 0;\n");
    code << fmt::format("for (auto& buffer : {}) {{\n", threadLocalBufferName);
    code << "const auto& str = buffer.str();\n";
    code << "out << str;\n";
    code << "total_rows += std::count(str.begin(), str.end(), '\\n');\n";
    code << "}\n\n";

    code << "if (db.profilingEnabled) {\n";
    code << "out << \"(\" << total_rows << \" row\" << (total_rows != 1 ? \"s\" : \"\") << \")\" << std::endl;\n";
    code << "}\n";

}
//---------------------------------------------------------------------------
void Print::consume(std::ostream& code, const Operator* child) {
    for (const auto&[name, expr] : output) {
        expr->produce(code);
    }
    code << "\n";

    code << "// " << helper::makeSourceCodeLocation() << "\n";

    code << threadLocalBufferName << ".local()";
    for (size_t i = 0; i < output.size(); ++i) {
        const auto&[_, expr] = output[i];
        code << fmt::format(" << {}.toString()", expr->getExpressionName());
        if (i + 1 < output.size()) code << " << \", \"";
    }
    code << " << std::endl;\n";
}
//---------------------------------------------------------------------------
void Print::optimize(std::unique_ptr<Operator>& thisRef, imlab::OptimizerPass pass) {
    input->optimize(input, pass);

    if (pass == OptimizerPass::PredicatePushdown) {
    }
}
//---------------------------------------------------------------------------
} // namespace imlab::algebra
//---------------------------------------------------------------------------