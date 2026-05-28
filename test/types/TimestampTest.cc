//---------------------------------------------------------------------------
#include "imlab/types/Timestamp.h"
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
std::string write_out(const Timestamp& t, Type ty) {
    std::ostringstream oss;
    Timestamp::output(oss, ty, t);
    return oss.str();
}
//---------------------------------------------------------------------------
} // namespace
//---------------------------------------------------------------------------
TEST(TimestampTest, InputValid) {
    Timestamp t = Timestamp::input("161", Type::Timestamp());
    EXPECT_EQ(t.value(), 161);
    EXPECT_EQ(write_out(t, Type::Timestamp()), "161");
}
//---------------------------------------------------------------------------
TEST(TimestampTest, InputInvalid) {
    EXPECT_THROW(Timestamp::input("hello world!", Type::Timestamp()), RuntimeException);
}
//---------------------------------------------------------------------------
