//---------------------------------------------------------------------------
#include "imlab/types/Integer.h"
#include "imlab/infra/Types.h"
#include "imlab/runtime/RuntimeException.h"

#include <sstream>
#include <string>
#include <gtest/gtest.h>
//---------------------------------------------------------------------------
using namespace imlab;
//---------------------------------------------------------------------------
namespace {
//---------------------------------------------------------------------------
void output_eq(const Integer& l, const Type& t, const std::string& expected) {
    std::ostringstream buf;
    Integer::output(buf, t, l);
    EXPECT_EQ(buf.str(), expected);
}
//---------------------------------------------------------------------------
} // namespace
//---------------------------------------------------------------------------
TEST(IntegerTests, Input) {
    Type t = Type::Integer();
    auto i = Integer::input("123", t);
    output_eq(i, t, "123");

    EXPECT_THROW(Integer::input("0x10", t), RuntimeException);
}
//---------------------------------------------------------------------------
TEST(IntegerTests, Add) {
    Type t = Type::Integer();
    auto i1 = Integer::input("10", t);
    auto i2 = Integer::input("17", t);
    output_eq(i1 + i2, t, "27");
}
//---------------------------------------------------------------------------
TEST(IntegerTests, Sub) {
    Type t = Type::Integer();
    auto i1 = Integer::input("10", t);
    auto i2 = Integer::input("17", t);
    output_eq(i1 - i2, t, "-7");
}
//---------------------------------------------------------------------------
TEST(IntegerTests, Mul) {
    Type t = Type::Integer();
    auto i1 = Integer::input("10", t);
    auto i2 = Integer::input("17", t);
    output_eq(i1 * i2, t, "170");
}
//---------------------------------------------------------------------------
TEST(IntegerTests, Div) {
    Type t = Type::Integer();
    auto i1 = Integer::input("99", t);
    auto i2 = Integer::input("11", t);
    output_eq(i1 / i2, t, "9");
    ASSERT_THROW(Integer::input("99", t) / Integer::input("0", t), RuntimeException);
}
//---------------------------------------------------------------------------