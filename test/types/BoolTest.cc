//---------------------------------------------------------------------------
#include "imlab/types/Bool.h"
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
void output_eq(const Bool& l, const Type& t, const std::string& expected) {
    std::ostringstream buf;
    Bool::output(buf, t, l);
    EXPECT_EQ(buf.str(), expected);
}
//---------------------------------------------------------------------------
} // namespace
//---------------------------------------------------------------------------
TEST(BoolTest, Input) {
    Type t = Type::Bool();
    for (auto v : {"t", "T", "true", "TRUE", " True ", "1", "y", "Y", "yes", "YES", " Yes "}) {
        auto i = Bool::input(v, t);
        output_eq(i, t, "true");
        EXPECT_TRUE(i.value());
    }

    for (auto v : {"f", "F", "false", "FALSE", " False ", "0", "n", "N", "no", "NO", " No "}) {
        auto i = Bool::input(v, t);
        output_eq(i, t, "false");
        EXPECT_FALSE(i.value());
    }

    EXPECT_THROW(Bool::input("0x10", t), RuntimeException);
}
//---------------------------------------------------------------------------
TEST(BoolTest, And) {
    Type t = Type::Bool();
    auto b1 = Bool::input("true", t);
    auto b2 = Bool::input("false", t);
    output_eq(b1 && b2, t, "false");
    output_eq(b2 && b1, t, "false");
    output_eq(b1 && Bool::input("true", t), t, "true");
    output_eq(b2 && Bool::input("false", t), t, "false");
}
//---------------------------------------------------------------------------
TEST(BoolTest, Or) {
    Type t = Type::Bool();
    auto b1 = Bool::input("true", t);
    auto b2 = Bool::input("false", t);
    output_eq(b1 || b2, t, "true");
    output_eq(b2 || b1, t, "true");
    output_eq(b1 || Bool::input("true", t), t, "true");
    output_eq(b2 || Bool::input("false", t), t, "false");
}
//---------------------------------------------------------------------------
TEST(BoolTest, Neg) {
    Type t = Type::Bool();
    auto b1 = Bool::input("true", t);
    auto b2 = Bool::input("false", t);
    output_eq(!b1, t, "false");
    output_eq(!b2, t, "true");
}
//---------------------------------------------------------------------------