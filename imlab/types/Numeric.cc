//---------------------------------------------------------------------------
#include "imlab/types/Numeric.h"
#include "imlab/infra/Types.h"
#include "imlab/runtime/RuntimeException.h"
#include <string>
#include <string_view>
#include <fmt/format.h>
//---------------------------------------------------------------------------
using namespace std;
//---------------------------------------------------------------------------
namespace {
//---------------------------------------------------------------------------
constexpr unsigned MAX_PRECISION_NUMERIC = 18u;
constexpr unsigned MAX_SCALE_NUMERIC = 18u;
//---------------------------------------------------------------------------
constexpr std::array<uint64_t, 19> NUMERIC_SHIFTS = {
    1ull, 10ull, 100ull, 1000ull, 10000ull, 100000ull, 1000000ull, 10000000ull, 100000000ull,
    1000000000ull, 10000000000ull, 100000000000ull, 1000000000000ull, 10000000000000ull, 100000000000000ull,
    1000000000000000ull, 10000000000000000ull, 100000000000000000ull, 1000000000000000000ull};
//---------------------------------------------------------------------------
} // namespace
//---------------------------------------------------------------------------
namespace imlab {
//---------------------------------------------------------------------------
Numeric Numeric::input(const string& s, const Type& type) {
    if (type.getClass() != Type::kNumeric) throw RuntimeException("type is not numeric");

    unsigned precision = type.getPrecision();
    unsigned scale = type.getScale();

    auto iter = s.begin();
    auto limit = iter + s.length();

    // Trim WS
    while ((iter != limit) && ((*iter) == ' ')) ++iter;
    while ((iter != limit) && ((*(limit - 1)) == ' ')) --limit;

    string_view sv(iter, limit);

    if (sv.empty()) throw RuntimeException("invalid input syntax for type numeric: empty");

    // handle sign
    bool neg = false;
    if (sv.front() == '+' || sv.front() == '-') {
        neg = (sv.front() == '-');
        sv.remove_prefix(1);
    }

    if (sv.empty()) throw RuntimeException("invalid input syntax for type numeric: no digits");

    uint64_t value = 0;
    bool fraction = false;
    unsigned decimals = 0;

    for (char c : sv) {
        if (c >= '0' && c <= '9') {
            value = value * 10 + static_cast<uint64_t>(c - '0');
            if (fraction) {
                ++decimals;
            }
        } else if (c == '.') {
            if (fraction) throw RuntimeException("invalid input syntax for type numeric: already in fraction");
            fraction = true;
        } else {
            throw RuntimeException(string("invalid input syntax for type numeric: \"") + s + "\"");
        }
    }

    if (decimals <= scale) {
        value *= NUMERIC_SHIFTS[scale - decimals];
    } else {
        uint64_t shift = NUMERIC_SHIFTS[decimals - scale];
        value = (value + shift / 2) / shift;
    }

    if (value >= NUMERIC_SHIFTS[precision]) {
        int exp = static_cast<int>(precision) - static_cast<int>(scale);
        ostringstream oss;
        oss << "numeric field overflow, a field with precision " << precision << ", scale " << scale
            << " must round to an absolute value less than 10^" << exp;
        throw RuntimeException(oss.str());
    }

    int64_t signedValue = static_cast<int64_t>(value);
    if (neg) signedValue = -signedValue;
    return Numeric(signedValue);
}
//---------------------------------------------------------------------------
void Numeric::output(ostream& os, const Type& type, const Numeric& n) {
    if (type.getClass() != Type::kNumeric) throw RuntimeException("type is not numeric");

    unsigned precision = type.getPrecision();
    unsigned scale = type.getScale();

    int64_t val = n.value_;
    string sign;
    uint64_t absVal;
    if (val < 0) {
        sign = "-";
        // careful with INT64_MIN
        if (val == numeric_limits<int64_t>::min()) {
            // convert using unsigned
            absVal = static_cast<uint64_t>(-(val + 1)) + 1;
        } else {
            absVal = static_cast<uint64_t>(-val);
        }
    } else {
        absVal = static_cast<uint64_t>(val);
    }

    string s = to_string(absVal);
    if (scale == 0) {
        os << sign << s;
        return;
    }

    if (scale >= precision || absVal < NUMERIC_SHIFTS[scale]) {
        // pad integer part to scale digits
        string padded = fmt::format("{:0>{}}", s, scale);
        os << sign << "0." << padded;
    } else {
        size_t intPartLen = s.size() - scale;
        os << sign << s.substr(0, intPartLen) << "." << s.substr(intPartLen);
    }
}
//---------------------------------------------------------------------------
Numeric Numeric::cast_precision(const Type&, const Type& new_type) const {
    uint64_t shift = NUMERIC_SHIFTS[new_type.getPrecision()];
    uint64_t absVal = value_ < 0 ? static_cast<uint64_t>(-value_) : static_cast<uint64_t>(value_);
    uint64_t newAbs = absVal % shift;
    int64_t newVal = static_cast<int64_t>(newAbs);
    if (value_ < 0) newVal = -newVal;
    return Numeric(newVal);
}
//---------------------------------------------------------------------------
Numeric Numeric::cast_scale(const Type& old_type, const Type& new_type) const {
    unsigned cur_scale = old_type.getScale();
    unsigned new_scale = new_type.getScale();
    int64_t result = value_;
    if (new_scale < cur_scale) {
        uint64_t div = NUMERIC_SHIFTS[cur_scale - new_scale];
        result = static_cast<int64_t>(value_) / static_cast<int64_t>(div);
    } else if (new_scale > cur_scale) {
        uint64_t mul = NUMERIC_SHIFTS[new_scale - cur_scale];
        result = static_cast<int64_t>(static_cast<uint64_t>(value_) * mul);
    }
    return Numeric(result);
}
//---------------------------------------------------------------------------
Type Numeric::result_type(NumericOp op, const Type& type) {
    unsigned precision = type.getPrecision();
    unsigned scale = type.getScale();
    unsigned new_precision = precision;
    unsigned new_scale = scale;
    switch (op) {
        case NumericOp::Add:
            new_precision = precision + 1;
            new_scale = scale;
            break;
        case NumericOp::Sub:
            new_precision = precision;
            new_scale = scale;
            break;
        case NumericOp::Mul:
            new_precision = precision + scale;
            new_scale = scale + scale;
            break;
    }
    if (new_precision > MAX_PRECISION_NUMERIC || new_scale > MAX_SCALE_NUMERIC) {
        throw RuntimeException("operation exceeds numeric limits");
    }
    return Type::Numeric(new_precision, new_scale);
}
//---------------------------------------------------------------------------
Numeric Numeric::operator+(const Numeric& o) const {
    return Numeric(value_ + o.value_);
}
//---------------------------------------------------------------------------
Numeric& Numeric::operator+=(const Numeric& o) {
    value_ += o.value_;
    return *this;
}
//---------------------------------------------------------------------------
Numeric Numeric::operator-(const Numeric& o) const {
    return Numeric(value_ - o.value_);
}
//---------------------------------------------------------------------------
Numeric& Numeric::operator-=(const Numeric& o) {
    value_ -= o.value_;
    return *this;
}
//---------------------------------------------------------------------------
Numeric Numeric::operator*(const Numeric& o) const {
    return Numeric(value_ * o.value_);
}
//---------------------------------------------------------------------------
Numeric& Numeric::operator*=(const Numeric& o) {
    value_ *= o.value_;
    return *this;
}
//---------------------------------------------------------------------------
bool Numeric::operator==(const Numeric& o) const {
    return value_ == o.value_;
}
//---------------------------------------------------------------------------
} // namespace imlab
//---------------------------------------------------------------------------