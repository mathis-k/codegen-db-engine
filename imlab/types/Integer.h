//---------------------------------------------------------------------------
#ifndef IMLAB_INTEGER_H
#define IMLAB_INTEGER_H
//---------------------------------------------------------------------------
#include <cstdint>
#include <ostream>
#include <string>
//---------------------------------------------------------------------------
namespace imlab {
//---------------------------------------------------------------------------
class Type;
//---------------------------------------------------------------------------
class Integer {
    /// The raw value
    int32_t value_;

    public:
    /// Constructor
    Integer() = default;
    /// Constructor
    explicit Integer(int32_t v) : value_(v) {}

    /// Hash function
    inline uint64_t hash() const { return std::hash<int32_t>()(value_); }

    /// Input function
    static Integer input(const std::string& s, const Type& type);
    /// Output function
    static void output(std::ostream& writer, const Type& type, const Integer& out);

    /// Arithmetic functions
    Integer operator+(const Integer& other) const;
    Integer& operator+=(const Integer& other);
    Integer operator-(const Integer& other) const;
    Integer& operator-=(const Integer& other);
    Integer operator*(const Integer& other) const;
    Integer& operator*=(const Integer& other);
    Integer operator/(const Integer& other) const;
    Integer& operator/=(const Integer& other);

    /// Comparison functions
    bool operator==(const Integer& o) const;
    auto operator<=>(const Integer& o) const { return value_ <=> o.value_; };

    /// Get the raw value
    int32_t value() const noexcept { return value_; }
};

//---------------------------------------------------------------------------
} // namespace imlab
//---------------------------------------------------------------------------
template <>
struct std::hash<imlab::Integer> {
    size_t operator()(const imlab::Integer& t) const noexcept { return t.hash(); }
};
//---------------------------------------------------------------------------
#endif //IMLAB_INTEGER_H
