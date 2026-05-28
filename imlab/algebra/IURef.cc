//---------------------------------------------------------------------------
#include "imlab/algebra/IURef.h"

#include <fmt/format.h>

#include "imlab/algebra/Expression.h"
#include "imlab/algebra/IU.h"
#include "imlab/infra/Helper.h"
//---------------------------------------------------------------------------
using namespace std;

//---------------------------------------------------------------------------
namespace imlab::algebra {
    //---------------------------------------------------------------------------
    IURef::IURef(const IU *iu_) : Expression(), iu(iu_) {}

    //---------------------------------------------------------------------------
    std::set<const IU *> IURef::collectIUs() const {
        return {iu};
    }

    //---------------------------------------------------------------------------
    void IURef::produce(ostream &out) const {
        out << "// " << helper::makeSourceCodeLocation() << "\n";
        out << fmt::format("auto {} = iu_0x{:x};\n", getExpressionName(), reinterpret_cast<uintptr_t>(iu));
    }

    //---------------------------------------------------------------------------
} // namespace imlab::algebra
//---------------------------------------------------------------------------
