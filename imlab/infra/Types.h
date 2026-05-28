//---------------------------------------------------------------------------
// Adapted from:
// HyPer
// (c) Thomas Neumann 2010
//---------------------------------------------------------------------------
#ifndef IMLAB_INFRA_TYPES_H
#define IMLAB_INFRA_TYPES_H
//---------------------------------------------------------------------------
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <cstring>
#include <ostream>
//---------------------------------------------------------------------------
namespace imlab {
//---------------------------------------------------------------------------
// A single type
// Required by test/parser/ParserTest.cc
struct Type {
    /// Type class
    enum Class : uint8_t {
        kBool,
        kInteger,
        kTimestamp,
        kNumeric,
        kChar,
        kVarchar,
        kText,
    };

    /// Extract the information of the code
    Class getClass() const { return tclass; }
    uint32_t getPrecision() const { return precision; }
    uint32_t getScale() const { return scale; }
    uint64_t getLength() const { return length; }

    /// Static methods to construct a column type
    static Type Bool();
    static Type Integer();
    static Type Timestamp();
    static Type Numeric(unsigned precision, unsigned scale);
    static Type Char(unsigned length);
    static Type Varchar(unsigned length);
    static Type Text();

    /// Equality operator
    bool operator==(const Type& other) const;
    /// Inequality operator
    bool operator!=(const Type& other) const { return !(*this == other); }

    /// Convert to usable type
    std::string toString() const;
    /// Get the storage type
    std::string getStorageType() const;
    /// Get the size of the underlying storage
    uint64_t getStorageSize() const;

    private:
    /// Type class
    Class tclass;

    /// The type argument (if any)
    union {
        // either the information for a numeric
        struct {
            uint32_t precision;
            uint32_t scale;
        };
        // or the length of a (var)char
        uint64_t length;
    };
};
//---------------------------------------------------------------------------
} // namespace imlab
//---------------------------------------------------------------------------
#endif // IMLAB_INFRA_TYPES_H
//---------------------------------------------------------------------------
