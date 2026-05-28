//---------------------------------------------------------------------------
#ifndef IMLAB_TIMESTAMP_H
#define IMLAB_TIMESTAMP_H
//---------------------------------------------------------------------------
#include <cstdint>
#include <ostream>
#include <string>
//---------------------------------------------------------------------------
namespace imlab {
//---------------------------------------------------------------------------
class Type;
//---------------------------------------------------------------------------
class Timestamp {
    /// The raw value
    int64_t value_;

    public:
    /// Constructor
    explicit Timestamp(int64_t value = 0) noexcept : value_(value) {}

    /// Hash function
    inline uint64_t hash() const { return std::hash<int64_t>()(value_); }

    /// Input function
    static Timestamp input(const std::string& s, const Type& type);
    /// Output function
    static void output(std::ostream& writer, const Type& type, const Timestamp& out);

    /// Get the raw value
    int64_t value() const noexcept { return value_; }

    bool operator==(const Timestamp& o) const { return value_ == o.value_; }
    auto operator<=>(const Timestamp& o) const { return value_ <=> o.value_; }
};
//---------------------------------------------------------------------------
} // namespace imlab
//---------------------------------------------------------------------------
template <>
struct std::hash<imlab::Timestamp> {
    size_t operator()(const imlab::Timestamp& t) const noexcept { return t.hash(); }
};
//---------------------------------------------------------------------------
#endif //IMLAB_TIMESTAMP_H
//---------------------------------------------------------------------------