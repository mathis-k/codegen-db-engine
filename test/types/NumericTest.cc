//---------------------------------------------------------------------------
#include "imlab/types/Numeric.h"
#include "imlab/runtime/RuntimeException.h"
#include "imlab/infra/Types.h"
#include <sstream>
#include <gtest/gtest.h>
//---------------------------------------------------------------------------
using namespace imlab;
//---------------------------------------------------------------------------
static void output_eq(const Numeric& n, const Type& t, const std::string& expected) {
    std::ostringstream oss;
    Numeric::output(oss, t, n);
    EXPECT_EQ(oss.str(), expected);
}
//---------------------------------------------------------------------------
TEST(NumericTest, Input) {
    Type type_5_2 = Type::Numeric(5, 2);
    Type type_3_5 = Type::Numeric(3, 5);
    Type type_1_0 = Type::Numeric(1, 0);
    Type type_2_0 = Type::Numeric(2, 0);
    Type type_4_2 = Type::Numeric(4, 2);
    Type type_7_15 = Type::Numeric(7, 15);

    EXPECT_NO_THROW(Numeric::input("123.45", type_5_2));
    EXPECT_NO_THROW(Numeric::input("+123.45", type_5_2));
    EXPECT_NO_THROW(Numeric::input("-123.45", type_5_2));
    EXPECT_NO_THROW(Numeric::input(".45", type_5_2));
    EXPECT_NO_THROW(Numeric::input("0.009", type_3_5));
    EXPECT_NO_THROW(Numeric::input("0.00123456789", type_3_5));
    EXPECT_NO_THROW(Numeric::input("1.001", type_1_0));
    EXPECT_NO_THROW(Numeric::input("  -1.001    ", type_1_0));

    Numeric n;
    ASSERT_NO_THROW(n = Numeric::input("+123.45", type_5_2));
    EXPECT_EQ(n.value(), 12345);
    output_eq(n, type_5_2, "123.45");

    ASSERT_NO_THROW(n = Numeric::input("-123.45", type_5_2));
    EXPECT_EQ(n.value(), -12345);
    output_eq(n, type_5_2, "-123.45");

    ASSERT_NO_THROW(n = Numeric::input("0.009", type_3_5));
    EXPECT_EQ(n.value(), 900);
    output_eq(n, type_3_5, "0.00900");

    ASSERT_NO_THROW(n = Numeric::input("0.00123456789", type_3_5));
    EXPECT_EQ(n.value(), 123);
    output_eq(n, type_3_5, "0.00123");

    ASSERT_NO_THROW(n = Numeric::input("0.00123499999", type_3_5));
    EXPECT_EQ(n.value(), 123);
    output_eq(n, type_3_5, "0.00123");

    ASSERT_NO_THROW(n = Numeric::input("0.00123500000", type_3_5));
    EXPECT_EQ(n.value(), 124);
    output_eq(n, type_3_5, "0.00124");

    ASSERT_NO_THROW(n = Numeric::input("1.001", type_1_0));
    EXPECT_EQ(n.value(), 1);
    output_eq(n, type_1_0, "1");

    ASSERT_NO_THROW(n = Numeric::input("1.5", type_1_0));
    EXPECT_EQ(n.value(), 2);
    output_eq(n, type_1_0, "2");

    ASSERT_NO_THROW(n = Numeric::input("1.5", type_2_0));
    EXPECT_EQ(n.value(), 2);
    output_eq(n, type_2_0, "2");

    ASSERT_NO_THROW(n = Numeric::input("99", type_2_0));
    EXPECT_EQ(n.value(), 99);
    output_eq(n, type_2_0, "99");

    ASSERT_NO_THROW(n = Numeric::input("099.090000", type_4_2));
    EXPECT_EQ(n.value(), 9909);
    output_eq(n, type_4_2, "99.09");

    EXPECT_THROW(Numeric::input("0.01", type_3_5), RuntimeException);
    EXPECT_THROW(Numeric::input("1.01", type_3_5), RuntimeException);
    EXPECT_THROW(Numeric::input("1.01.03", type_7_15), RuntimeException);
    EXPECT_THROW(Numeric::input("21", type_1_0), RuntimeException);
}
//---------------------------------------------------------------------------
TEST(NumericTest, Add) {
    Type type_1_0 = Type::Numeric(1, 0);
    Type type_2_0 = Type::Numeric(2, 0);

    Type result_type = Numeric::result_type(NumericOp::Add, type_1_0);
    Numeric a, b;
    ASSERT_NO_THROW(a = Numeric::input("5", type_1_0));
    ASSERT_NO_THROW(b = Numeric::input("4", type_1_0));
    Numeric result = a + b;
    output_eq(result, result_type, "9");

    result_type = Numeric::result_type(NumericOp::Add, type_2_0);
    ASSERT_NO_THROW(a = Numeric::input("-10", type_2_0));
    ASSERT_NO_THROW(b = Numeric::input("15", type_2_0));
    result = a + b;
    output_eq(result, result_type, "5");
}
//---------------------------------------------------------------------------
TEST(NumericTest, Sub) {
    Type type_1_0 = Type::Numeric(1, 0);

    Type result_type = Numeric::result_type(NumericOp::Sub, type_1_0);
    Numeric a, b;
    ASSERT_NO_THROW(a = Numeric::input("5", type_1_0));
    ASSERT_NO_THROW(b = Numeric::input("4", type_1_0));
    Numeric result = a - b;

    output_eq(result, result_type, "1");
}
//---------------------------------------------------------------------------
TEST(NumericTest, Mul) {
    Type type_4_2 = Type::Numeric(4, 2);
    Type type_2_0 = Type::Numeric(2, 0);
    Type type_5_2 = Type::Numeric(5, 2);

    Type result_type = Numeric::result_type(NumericOp::Mul, type_4_2);
    Numeric a, b;
    ASSERT_NO_THROW(a = Numeric::input("12.34", type_4_2));
    ASSERT_NO_THROW(b = Numeric::input("56.78", type_4_2));
    Numeric result = a * b;
    output_eq(result, result_type, "700.6652");

    result_type = Numeric::result_type(NumericOp::Mul, type_2_0);
    ASSERT_NO_THROW(a = Numeric::input("2", type_2_0));
    ASSERT_NO_THROW(b = Numeric::input("5", type_2_0));
    result = a * b;
    output_eq(result, result_type, "10");

    result_type = Numeric::result_type(NumericOp::Mul, type_2_0);
    ASSERT_NO_THROW(a = Numeric::input("10", type_2_0));
    ASSERT_NO_THROW(b = Numeric::input("-10", type_2_0));
    result = a * b;
    output_eq(result, result_type, "-100");

    result_type = Numeric::result_type(NumericOp::Mul, type_5_2);
    ASSERT_NO_THROW(a = Numeric::input("10", type_5_2));
    ASSERT_NO_THROW(b = Numeric::input("-10", type_5_2));
    result = a * b;
    output_eq(result, result_type, "-100.0000");
}
//---------------------------------------------------------------------------
TEST(NumericTest, Cmp) {
    Type type_1_0 = Type::Numeric(1, 0);

    Numeric a, b, c, d;
    ASSERT_NO_THROW(a = Numeric::input("5", type_1_0));
    ASSERT_NO_THROW(b = Numeric::input("4", type_1_0));
    ASSERT_NO_THROW(c = Numeric::input("-1", type_1_0));
    ASSERT_NO_THROW(d = Numeric::input("4", type_1_0));

    EXPECT_GT(a, b);
    EXPECT_LT(c, a);
    EXPECT_LE(b, d);

    EXPECT_EQ(b, d);
}
//---------------------------------------------------------------------------
TEST(NumericTest, CastPrecision) {
    Type type_5_3 = Type::Numeric(5, 3);
    Type type_4_3 = Type::Numeric(4, 3);

    Numeric a, b;
    ASSERT_NO_THROW(a = Numeric::input("12.345", type_5_3));
    ASSERT_NO_THROW(b = a.cast_precision(type_5_3, type_4_3));
    output_eq(b, type_4_3, "2.345");
}
//---------------------------------------------------------------------------
TEST(NumericTest, CastScale) {
    Type type_5_3 = Type::Numeric(5, 3);
    Type type_5_2 = Type::Numeric(5, 2);

    Numeric a, b;
    ASSERT_NO_THROW(a = Numeric::input("12.345", type_5_3));
    ASSERT_NO_THROW(b = a.cast_scale(type_5_3, type_5_2));
    EXPECT_EQ(b.value(), 1234);
    output_eq(b, type_5_2, "12.34");
}
//---------------------------------------------------------------------------