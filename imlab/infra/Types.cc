//---------------------------------------------------------------------------
// IMLAB
//---------------------------------------------------------------------------
#include "imlab/infra/Types.h"
#include "imlab/types/Bool.h"
#include "imlab/types/Integer.h"
#include "imlab/types/Numeric.h"
#include "imlab/types/Text.h"
#include "imlab/types/Timestamp.h"
#include <utility>
#include <fmt/format.h>
//---------------------------------------------------------------------------
namespace imlab {
//---------------------------------------------------------------------------
Type Type::Bool() {
    Type t;
    t.tclass = kBool;
    return t;
}
//---------------------------------------------------------------------------
Type Type::Integer() {
    Type t;
    t.tclass = kInteger;
    return t;
}
//---------------------------------------------------------------------------
Type Type::Timestamp() {
    Type t;
    t.tclass = kTimestamp;
    return t;
}
//---------------------------------------------------------------------------
Type Type::Numeric(unsigned precision, unsigned scale) {
    Type t;
    t.tclass = kNumeric;
    t.scale = scale;
    t.precision = precision;
    return t;
}
//---------------------------------------------------------------------------
Type Type::Char(unsigned length) {
    Type t;
    t.tclass = kChar;
    t.length = length;
    return t;
}
//---------------------------------------------------------------------------
Type Type::Varchar(unsigned length) {
    Type t;
    t.tclass = kVarchar;
    t.length = length;
    return t;
}
//---------------------------------------------------------------------------
Type Type::Text() {
    Type t;
    t.tclass = kText;
    return t;
}
//---------------------------------------------------------------------------
bool Type::operator==(const Type& other) const {
    switch (tclass) {
        case kBool:
        case kInteger:
        case kTimestamp:
        case kText:
            return tclass == other.tclass;
        case kNumeric:
            return tclass == other.tclass && precision == other.precision && scale == other.scale;
        case kChar:
        case kVarchar:
            return tclass == other.tclass && length == other.length;
    }
    std::unreachable();
}
//---------------------------------------------------------------------------
std::string Type::toString() const {
    switch (tclass) {
        case kBool: return "Bool()";
        case kInteger: return "Integer()";
        case kTimestamp: return "Timestamp()";
        case kNumeric: return fmt::format("Numeric({}, {})", precision, scale);
        case kChar: return fmt::format("Char({})", length);
        case kVarchar: return fmt::format("Varchar({})", length);
        case kText: return fmt::format("Text()");
    }
    std::unreachable();
}
//---------------------------------------------------------------------------
std::string Type::getStorageType() const {
    switch (tclass) {
        case kBool: return "Bool";
        case kInteger: return "Integer";
        case kTimestamp: return "Timestamp";
        case kNumeric: return fmt::format("Numeric", precision, scale);
        case kChar:
        case kVarchar:
        case kText: return fmt::format("Text");
    }
    std::unreachable();
}
//---------------------------------------------------------------------------
uint64_t Type::getStorageSize() const {
    switch (tclass) {
        case kBool: return sizeof(imlab::Bool);
        case kInteger: return sizeof(imlab::Integer);
        case kTimestamp: return sizeof(imlab::Timestamp);
        case kNumeric: return sizeof(imlab::Numeric);
        case kChar:
        case kVarchar:
        case kText: return sizeof(imlab::Text);
    }
    std::unreachable();
}
//---------------------------------------------------------------------------
} // namespace imlab