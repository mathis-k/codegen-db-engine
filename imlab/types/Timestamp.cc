//---------------------------------------------------------------------------
#include "imlab/types/Timestamp.h"
#include "imlab/infra/Types.h"
#include "imlab/runtime/RuntimeException.h"
#include <cassert>
#include <sstream>
//---------------------------------------------------------------------------
namespace imlab {
//---------------------------------------------------------------------------
Timestamp Timestamp::input(const std::string& in, const Type& type) {
    assert(type.getClass() == Type::kTimestamp);
    try {
        size_t idx = 0;
        const long long v = std::stoll(in, &idx, 10);
        if (idx != in.size()) {
            throw RuntimeException("invalid integer input");
        }
        return Timestamp(v);
    } catch (const std::invalid_argument&) {
        throw RuntimeException("invalid integer input");
    } catch (const std::out_of_range&) {
        throw RuntimeException("integer out of range");
    }
}
//---------------------------------------------------------------------------
void Timestamp::output(std::ostream& writer, const imlab::Type& type, const Timestamp& out) {
    assert(type.getClass() == Type::kTimestamp);
    writer << out.value();
}
//---------------------------------------------------------------------------
}
//---------------------------------------------------------------------------