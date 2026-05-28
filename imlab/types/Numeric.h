//---------------------------------------------------------------------------
#ifndef IMLAB_NUMERIC_H
#define IMLAB_NUMERIC_H
//---------------------------------------------------------------------------
#include "imlab/infra/Types.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <sstream>
#include <string>
#include <string_view>
//---------------------------------------------------------------------------
namespace imlab {
//---------------------------------------------------------------------------
enum class NumericOp : uint8_t { Add,
                                 Sub,
                                 Mul };
//---------------------------------------------------------------------------
class Numeric {
    /// The raw value
    int64_t value_{0};

    public:
    /// Constructor
    Numeric() = default;
    /// Constructor
    explicit Numeric(int64_t v) : value_(v) {}

    /// Hash function
    inline uint64_t hash() const { return std::hash<int64_t>()(value_); }

    /// Input function
    static Numeric input(const std::string& s, const Type& type);
    /// Output function
    static void output(std::ostream& os, const Type& type, const Numeric& n);

    /// Cast precision
    Numeric cast_precision(const Type& /*old_type*/, const Type& new_type) const;
    /// Cast scale
    Numeric cast_scale(const Type& old_type, const Type& new_type) const;

    /// Determine result type of an operation
    static Type result_type(NumericOp op, const Type& type);

    /// Arithmetic functions
    Numeric operator+(const Numeric& o) const;
    Numeric& operator+=(const Numeric& o);
    Numeric operator-(const Numeric& o) const;
    Numeric& operator-=(const Numeric& o);
    Numeric operator*(const Numeric& o) const;
    Numeric& operator*=(const Numeric& o);

    // Comparison functions
    bool operator==(const Numeric& o) const;
    auto operator<=>(const Numeric& o) const { return value_ <=> o.value_; }

    /// Get the raw value
    int64_t value() const noexcept { return value_; }
};
//---------------------------------------------------------------------------
} // namespace imlab
//---------------------------------------------------------------------------
template <>
struct std::hash<imlab::Numeric> {
    size_t operator()(const imlab::Numeric& t) const noexcept { return t.hash(); }
};
//---------------------------------------------------------------------------
#endif //IMLAB_NUMERIC_H
//---------------------------------------------------------------------------