//---------------------------------------------------------------------------
#ifndef IMLAB_BOOL_H
#define IMLAB_BOOL_H
//---------------------------------------------------------------------------
#include <cstdint>
#include <ostream>
#include <string>
//---------------------------------------------------------------------------
namespace imlab {
//---------------------------------------------------------------------------
class Type;
//---------------------------------------------------------------------------
class Bool {
    /// The raw value
    bool value_;

    public:
    /// Constructor
    Bool() = default;
    /// Constructor
    explicit Bool(bool v) : value_(v) {}

    /// Hash function
    inline uint64_t hash() const { return std::hash<bool>()(value_); }

    /// Input function
    static Bool input(const std::string& s, const Type& type);
    /// Output function
    static void output(std::ostream& writer, const Type& type, const Bool& out);

    /// Logic functions
    Bool operator&&(const Bool& other) const;
    Bool operator||(const Bool& other) const;
    Bool operator!() const;

    /// Comparison functions
    bool operator==(const Bool& o) const;
    auto operator<=>(const Bool& o) const { return value_ <=> o.value_; };

    /// Get the raw value
    bool value() const noexcept { return value_; }
};

//---------------------------------------------------------------------------
} // namespace imlab
//---------------------------------------------------------------------------
template <>
struct std::hash<imlab::Bool> {
    size_t operator()(const imlab::Bool& t) const noexcept { return t.hash(); }
};
//---------------------------------------------------------------------------
#endif //IMLAB_BOOL_H
