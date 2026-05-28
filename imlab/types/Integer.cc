//---------------------------------------------------------------------------
#include "imlab/types/Integer.h"
#include "imlab/infra/Types.h"
#include "imlab/runtime/RuntimeException.h"
#include <limits>
#include <ostream>
//---------------------------------------------------------------------------
using namespace std;
//---------------------------------------------------------------------------
namespace imlab {
//---------------------------------------------------------------------------
Integer Integer::input(const string& s, const Type& type) {
    if (type.getClass() != Type::kInteger) throw RuntimeException("type mismatch");
    size_t idx = 0;
    long v = 0.0;
    try {
        v = stol(s, &idx, 10);
    } catch (const exception& e) {
        throw RuntimeException("parse error");
    }
    if (idx != s.size()) throw RuntimeException("parse error");
    // ensure fits in int32_t
    if (v < numeric_limits<int32_t>::min() || v > numeric_limits<int32_t>::max()) {
        throw RuntimeException("out of range");
    }
    return Integer(static_cast<int32_t>(v));
}
//---------------------------------------------------------------------------
void Integer::output(ostream& writer, const Type& type, const Integer& out) {
    if (type.getClass() != Type::kInteger) throw RuntimeException("type mismatch");
    writer << out.value_;
}
//---------------------------------------------------------------------------
Integer Integer::operator+(const Integer& other) const {
    return Integer(value_ + other.value_);
}
//---------------------------------------------------------------------------
Integer& Integer::operator+=(const Integer& other) {
    value_ += other.value_;
    return *this;
}
//---------------------------------------------------------------------------
Integer Integer::operator-(const Integer& other) const {
    return Integer(value_ - other.value_);
}
//---------------------------------------------------------------------------
Integer& Integer::operator-=(const Integer& other) {
    value_ -= other.value_;
    return *this;
}
//---------------------------------------------------------------------------
Integer Integer::operator*(const Integer& other) const {
    return Integer(value_ * other.value_);
}
//---------------------------------------------------------------------------
Integer& Integer::operator*=(const Integer& other) {
    value_ *= other.value_;
    return *this;
}
//---------------------------------------------------------------------------
Integer Integer::operator/(const Integer& other) const {
    if (!other.value_) throw RuntimeException("division by zero");
    return Integer(value_ / other.value_);
}
//---------------------------------------------------------------------------
Integer& Integer::operator/=(const Integer& other) {
    if (!other.value_) throw RuntimeException("division by zero");
    value_ /= other.value_;
    return *this;
}
//---------------------------------------------------------------------------
bool Integer::operator==(const Integer& o) const { return value_ == o.value_; }
//---------------------------------------------------------------------------
} // namespace imlab
//---------------------------------------------------------------------------