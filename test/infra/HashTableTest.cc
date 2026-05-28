#include "imlab/infra/HashTable.h"
#include "imlab/infra/Hash.h"
#include "imlab/types/Integer.h"
#include <gtest/gtest.h>
//---------------------------------------------------------------------------
using namespace imlab;
//---------------------------------------------------------------------------
class HashTableTest : public ::testing::Test {
    protected:
    using TestHashTable = LazyMultiMap<Key<Integer>, Integer>;
    TestHashTable hash_table;
};
//---------------------------------------------------------------------------
TEST_F(HashTableTest, InsertAndRetrieveSingleElement) {
    hash_table.insert(Key<Integer>(Integer(1)), Integer(100));
    hash_table.finalize();

    auto [begin, end] = hash_table.equal_range(Key<Integer>(Integer(1)));
    EXPECT_NE(begin, end);
    EXPECT_EQ(begin->value, Integer(100));
}
//---------------------------------------------------------------------------
TEST_F(HashTableTest, InsertAndRetrieveMultipleElements) {
    hash_table.insert(Key<Integer>(Integer(1)), Integer(100));
    hash_table.insert(Key<Integer>(Integer(2)), Integer(200));
    hash_table.insert(Key<Integer>(Integer(3)), Integer(300));
    hash_table.finalize();

    auto [begin, end] = hash_table.equal_range(Key<Integer>(Integer(2)));
    EXPECT_NE(begin, end);
    EXPECT_EQ(begin->value, Integer(200));
}
//---------------------------------------------------------------------------
TEST_F(HashTableTest, NotFoundElement) {
    hash_table.insert(Key<Integer>(Integer(1)), Integer(100));
    hash_table.finalize();

    auto [begin, end] = hash_table.equal_range(Key<Integer>(Integer(999)));
    EXPECT_EQ(begin, end);
}
//---------------------------------------------------------------------------
TEST_F(HashTableTest, HandleCollisions) {
    hash_table.insert(Key<Integer>(Integer(1)), Integer(100));
    hash_table.insert(Key<Integer>(Integer(1)), Integer(101));
    hash_table.finalize();

    auto [begin, end] = hash_table.equal_range(Key<Integer>(Integer(1)));
    EXPECT_NE(begin, end);
    int count = 0;
    for (auto it = begin; it != end; ++it) {
        count++;
    }
    EXPECT_EQ(count, 2);
}
//---------------------------------------------------------------------------