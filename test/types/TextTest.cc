//---------------------------------------------------------------------------
#include "imlab/types/Text.h"
#include "imlab/infra/Types.h"
#include <sstream>
#include <unordered_map>
#include <unordered_set>
#include <gtest/gtest.h>
//---------------------------------------------------------------------------
using namespace imlab;
//---------------------------------------------------------------------------
namespace {
//---------------------------------------------------------------------------
void output_eq(const Text& l, const Type t, const std::string& expected) {
    std::ostringstream buf;
    Text::output(buf, t, l);
    EXPECT_EQ(buf.str(), expected);
}
//---------------------------------------------------------------------------
} // namespace
//---------------------------------------------------------------------------
TEST(TextTest, Input) {
    auto c = Text::input("hello world!", Type::Text());
    output_eq(c, Type::Text(), "hello world!");

    auto c2 = Text::input("hello world!     ", Type::Char(42));
    output_eq(c2, Type::Char(42), "hello world!     ");

    auto c3 = Text::input("hello", Type::Varchar(8));
    output_eq(c3, Type::Varchar(8), "hello");

    auto c4 = Text::input("", Type::Text());
    output_eq(c4, Type::Text(), "");
}
//---------------------------------------------------------------------------
TEST(TextTest, Equality) {
    // inline strings (<= 12)
    auto t1 = Text::input("hello", Type::Text());
    auto t2 = Text::input("hello", Type::Text());
    auto t3 = Text::input("world", Type::Text());
    EXPECT_EQ(t1, t2);
    EXPECT_NE(t1, t3);

    // heap-allocated strings (> 12)
    const std::string long_str = "hello world this is a long string";
    auto t4 = Text::input(long_str, Type::Text());
    auto t5 = Text::input(long_str, Type::Text());
    auto t6 = Text::input("hello world this is different text", Type::Text());
    EXPECT_EQ(t4, t5);
    EXPECT_NE(t4, t6);

    // inline vs heap
    auto t7 = Text::input("short", Type::Text());
    auto t8 = Text::input("this is a much longer string", Type::Text());
    EXPECT_NE(t7, t8);

    // empty strings
    auto t9 = Text::input("", Type::Text());
    auto t10 = Text::input("", Type::Text());
    EXPECT_EQ(t9, t10);
}
//---------------------------------------------------------------------------
TEST(TextTest, Ordering) {
    // inline ordering
    auto a = Text::input("apple", Type::Text());
    auto b = Text::input("banana", Type::Text());
    auto a2 = Text::input("apple", Type::Text());
    EXPECT_LT(a, b);
    EXPECT_GT(b, a);
    EXPECT_LE(a, a2);
    EXPECT_GE(a, a2);

    // heap ordering
    auto h1 = Text::input("this is a long string alpha", Type::Text());
    auto h2 = Text::input("this is a long string beta", Type::Text());
    EXPECT_LT(h1, h2);
    EXPECT_GT(h2, h1);

    // inline vs heap ordering
    auto inline_s = Text::input("zzz", Type::Text());
    auto heap_s = Text::input("aaa this is a longer string", Type::Text());
    EXPECT_LT(heap_s, inline_s);

    // empty ordering
    auto empty = Text::input("", Type::Text());
    auto single = Text::input("a", Type::Text());
    EXPECT_LT(empty, single);
}
//---------------------------------------------------------------------------
TEST(TextTest, HashAndContainers) {
    // equal texts produce equal hashes
    auto t1 = Text::input("hello", Type::Text());
    auto t2 = Text::input("hello", Type::Text());
    std::hash<Text> hasher;
    EXPECT_EQ(hasher(t1), hasher(t2));

    // different texts usually produce different hashes
    auto t3 = Text::input("world", Type::Text());
    EXPECT_NE(hasher(t1), hasher(t3));

    // heap-allocated equal texts
    const std::string long_str = "this is a long string for testing";
    auto th1 = Text::input(long_str, Type::Text());
    auto th2 = Text::input(long_str, Type::Text());
    EXPECT_EQ(hasher(th1), hasher(th2));

    // unordered_set usage
    std::unordered_set<Text> set;
    set.insert(Text::input("apple", Type::Text()));
    set.insert(Text::input("banana", Type::Text()));
    set.insert(Text::input("apple", Type::Text())); // duplicate
    EXPECT_EQ(set.size(), 2u);

    // unordered_map usage
    std::unordered_map<Text, int> map;
    map.emplace(Text::input("key1", Type::Text()), 42);
    map.emplace(Text::input("key2", Type::Text()), 100);
    auto lookup_key = Text::input("key1", Type::Text());
    auto it = map.find(lookup_key);
    ASSERT_NE(it, map.end());
    EXPECT_EQ(it->second, 42);
}
//---------------------------------------------------------------------------
TEST(TextTest, Cmp) {
    auto c = Text::input("hello world!", Type::Text());
    EXPECT_EQ(c, c);
    EXPECT_TRUE(c == c);

    auto c2 = Text::input("Hello world!", Type::Text());
    EXPECT_NE(c, c2);
    EXPECT_TRUE(c2 < c);
}
//---------------------------------------------------------------------------