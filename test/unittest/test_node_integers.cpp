#include <catch2/catch_test_macros.hpp>

#include "ki_cas_node_integers.h"
#include "ki_cas_node_pool.h"

#include "ki_cas_big_num_wrapper.h"

using namespace KiCAS2;
using namespace KiCAS2::Node;

// Expected functions can be evaluated at compile time
static_assert(IntegerTestAccessor::_0.payload == 0);
static_assert(IntegerTestAccessor::_0.metadata.type == TypeZero);
static_assert(&Integer::getStaticMemoisedPositive(0) == &IntegerTestAccessor::_0);
static_assert(&Integer::getStaticMemoisedNegative(0) == &IntegerTestAccessor::_0);

TEST_CASE( "downcast" ) {
    REQUIRE(&NativeIntegerNode::downcast(IntegerTestAccessor::_0.metadata) == &IntegerTestAccessor::_0);
}

TEST_CASE( "Static memoised integers" ) {
    for(uint64_t val = 0; val <= IntegerTestAccessor::staticMemoisedMax; val++){
        const auto& node = Integer::getStaticMemoisedPositive(val);
        REQUIRE_NO_COUNT(node.metadata.type == ((val > 0) ? TypeIntNativePos : TypeZero));
        REQUIRE_NO_COUNT(node.payload == val);
    }

    for(uint64_t val = 0; val <= IntegerTestAccessor::staticMemoisedMin; val++){
        const auto& node = Integer::getStaticMemoisedNegative(val);
        REQUIRE_NO_COUNT(node.metadata.type == ((val > 0) ? TypeIntNativeNeg : TypeZero));
        REQUIRE_NO_COUNT(node.payload == val);
    }
}

#ifndef NDEBUG
TEST_CASE( "Invalid request for static memoised integer" ) {
    REQUIRE_THROWS(Integer::getStaticMemoisedNegative(IntegerTestAccessor::staticMemoisedMin + 1));
    REQUIRE_THROWS(Integer::getStaticMemoisedPositive(IntegerTestAccessor::staticMemoisedMax + 1));
}
#endif

#ifndef NDEBUG
TEST_CASE( "Invalid request for dynamically allocated integer" ) {
    NodePool pool;
    REQUIRE_THROWS(IntegerTestAccessor::createIntNoMemoise<false>(IntegerTestAccessor::staticMemoisedMin, pool));
    REQUIRE_THROWS(IntegerTestAccessor::createIntNoMemoise<true>(IntegerTestAccessor::staticMemoisedMax, pool));
}
#endif

template<bool is_positive>
void memoisedRangeCheck(int64_t val, NodePool& pool){
    __mpz_struct big_val;
    if(is_positive) mpz_init_set_u64(&big_val, val);
    else mpz_init_set_si(&big_val, static_cast<long>(-val));

    const NativeIntegerNode& expected = IntegerTestAccessor::getStaticMemoised<is_positive>(val);
    REQUIRE_NO_COUNT(&IntegerTestAccessor::createInt<is_positive>(val, pool) == &expected);
    REQUIRE_NO_COUNT(&IntegerTestAccessor::memoiseInt<is_positive>(val, pool) == &expected);
    REQUIRE_NO_COUNT(Integer::memoiseIntWithCopy(big_val, pool) == expected);
    REQUIRE_NO_COUNT(Integer::memoiseIntWithOwnership(big_val, pool) == expected);
    REQUIRE_NO_COUNT(&IntegerTestAccessor::memoiseIntNodeWithCopy<is_positive>(expected, pool) == &expected);
    REQUIRE_NO_COUNT(&IntegerTestAccessor::memoiseIntNodeFromSamePoolWithOwnership<is_positive>(expected, pool) == &expected);
}

TEST_CASE( "Range of static memoised integers" ) {
    NodePool pool;
    for(uint64_t val = 0; val < IntegerTestAccessor::staticMemoisedMax; val++)
        memoisedRangeCheck<true>(val, pool);
    for(uint64_t val = 0; val < IntegerTestAccessor::staticMemoisedMin; val++)
        memoisedRangeCheck<false>(val, pool);
    LEAK_CHECK_REQUIRE(isAllGmpMemoryFreed_resetIfNot());
}

TEST_CASE( "Range of dynamically memoised word integers" ) {
    NodePool pool;

    const uint64_t val1 = IntegerTestAccessor::staticMemoisedMax + 1;
    const auto& node1 = Integer::memoiseIntPositive(val1, pool);
    REQUIRE(&Integer::memoiseIntPositive(val1, pool) == &node1);
    const auto& node1a = Integer::createIntPositive(val1, pool);
    REQUIRE(&node1a != &node1);
    REQUIRE(&Integer::memoisePositiveIntNodeWithCopy(node1a, pool) == &node1);
    REQUIRE(&Integer::memoisePositiveIntNodeFromSamePoolWithOwnership(node1a, pool) == &node1);

    const uint64_t val2 = IntegerTestAccessor::staticMemoisedMin + 1;
    const auto& node2 = Integer::memoiseIntNegative(val2, pool);
    REQUIRE(&Integer::memoiseIntNegative(val2, pool) == &node2);
    const auto& node2a = Integer::createIntNegative(val2, pool);
    REQUIRE(&node2a != &node2);
    REQUIRE(&Integer::memoiseNegativeIntNodeWithCopy(node2a, pool) == &node2);
    REQUIRE(&Integer::memoiseNegativeIntNodeFromSamePoolWithOwnership(node2a, pool) == &node2);
}

__mpz_struct makeBigInt(mp_limb_t low_word) {
    constexpr int num_limbs = static_cast<int>(sizeof(uint64_t) / sizeof(mp_limb_t)) + 1;
    __mpz_struct val;
    mpz_init2(&val, num_limbs * (8 * sizeof(mp_limb_t)));
    val._mp_size = num_limbs;
    for(int i = 1; i < num_limbs - 1; i++) val._mp_d[i] = 0;
    val._mp_d[num_limbs - 1] = 1;
    val._mp_d[0] = low_word;

    return val;
}

TEST_CASE( "createIntWithCopy - big" ) {
    __mpz_struct val = makeBigInt(5);
    __mpz_struct val2 = makeBigInt(5);

    {
        NodePool pool;
        const auto& node_with_copy = Integer::createIntWithCopy(val, pool);
        REQUIRE(node_with_copy.payload._mp_d != val._mp_d);

        // Value can be read when lifetime of original expires
        mpz_clear(&val);
        REQUIRE(node_with_copy.payload._mp_d[0] == 5);

        // Same value still results in node creation
        REQUIRE(&Integer::createIntWithCopy(val2, pool) != &node_with_copy);
    }

    // External value is still valid after NodePool is freed
    REQUIRE(val2._mp_d[0] == 5);
    mpz_clear(&val2);

    LEAK_CHECK_REQUIRE(isAllGmpMemoryFreed_resetIfNot());
}

TEST_CASE( "createIntWithOwnership - big" ) {
    __mpz_struct val = makeBigInt(5);

    {
        NodePool pool;
        const auto& node_with_ownership = Integer::createIntWithOwnership(val, pool);
        REQUIRE(node_with_ownership.payload._mp_d == val._mp_d);

        // Same value still results in node creation
        __mpz_struct val2 = makeBigInt(5);
        REQUIRE(&Integer::createIntWithOwnership(val2, pool) != &node_with_ownership);
    }

    // Allocated big int memory was claimed by the NodePool and freed on deletion
    LEAK_CHECK_REQUIRE(isAllGmpMemoryFreed_resetIfNot());
}

TEST_CASE( "memoiseIntWithCopy - big" ) {
    __mpz_struct val = makeBigInt(5);
    __mpz_struct val2 = makeBigInt(5);
    __mpz_struct val3 = makeBigInt(4);

    {
        NodePool pool;
        const auto& node_with_copy = BigIntegerNode::downcast(
            Integer::memoiseIntWithCopy(val, pool));
        REQUIRE(node_with_copy.payload._mp_d != val._mp_d);

        // Value can be read when lifetime of original expires
        mpz_clear(&val);
        REQUIRE(node_with_copy.payload._mp_d[0] == 5);

        // Memoised value is retrieved for subsequent lookups
        REQUIRE(Integer::memoiseIntWithCopy(val2, pool) == node_with_copy);
        mpz_clear(&val2);

        // Different value is memoised
        REQUIRE(Integer::memoiseIntWithCopy(val3, pool) != node_with_copy);
    }

    // External value is still valid after NodePool is freed
    REQUIRE(val3._mp_d[0] == 4);
    mpz_clear(&val3);

    LEAK_CHECK_REQUIRE(isAllGmpMemoryFreed_resetIfNot());
}

TEST_CASE( "memoiseIntWithOwnership - big" ) {
    __mpz_struct val = makeBigInt(5);

    {
        NodePool pool;
        const auto& node_with_orig = Integer::memoiseIntWithOwnership(val, pool);
        REQUIRE(BigIntegerNode::downcast(node_with_orig).payload._mp_d == val._mp_d);

        // Memoised value is retrieved for subsequent lookups
        __mpz_struct val2 = makeBigInt(5);
        REQUIRE(Integer::memoiseIntWithOwnership(val2, pool) == node_with_orig);

        // Different value is memoised
        __mpz_struct val3 = makeBigInt(4);
        REQUIRE(Integer::memoiseIntWithOwnership(val3, pool) != node_with_orig);
    }

    // Allocated big int memory was claimed by the NodePool and freed on deletion
    LEAK_CHECK_REQUIRE(isAllGmpMemoryFreed_resetIfNot());
}

TEST_CASE( "memoiseIntNodeWithCopy - big" ) {
    __mpz_struct val = makeBigInt(5);
    const BigIntegerNode* node_with_copy = nullptr;

    {
        NodePool outer_pool;
        {
            NodePool inner_pool;
            const auto& node = BigIntegerNode::downcast(
                Integer::memoiseIntWithOwnership(val, inner_pool));
            node_with_copy = &BigIntegerNode::downcast(
                Integer::memoiseIntNodeWithCopy(node, outer_pool));
            REQUIRE(node_with_copy != &node);

            // Memoised value is retrieved for subsequent lookups
            REQUIRE(&Integer::memoiseIntWithCopy(val, outer_pool) == &node_with_copy->metadata);
        }

        // Value can be read when lifetime of original expires because
        // it was copied to outer context
        REQUIRE(node_with_copy->payload._mp_d[0] == 5);
    }

    // All memory is freed
    LEAK_CHECK_REQUIRE(isAllGmpMemoryFreed_resetIfNot());
}

TEST_CASE( "memoiseIntNodeFromSamePoolNoCopy - big" ) {
    __mpz_struct val = makeBigInt(5);
    const BigIntegerNode* node_with_copy = nullptr;

    {
        NodePool pool;
        const auto& not_node = BigIntegerNode::downcast(
            Integer::createIntWithCopy(val, pool));
        const auto& node = BigIntegerNode::downcast(
            Integer::createIntWithCopy(val, pool));
        REQUIRE(&node != &not_node);

        node_with_copy = &BigIntegerNode::downcast(
            Integer::memoiseIntNodeFromSamePoolWithOwnership(node, pool));
        REQUIRE(node_with_copy == &node);

        // Memoised value is retrieved for subsequent lookups
        REQUIRE(&Integer::memoiseIntWithCopy(val, pool) == &node_with_copy->metadata);
    }

    // All memory is freed
    mpz_clear(&val);
    LEAK_CHECK_REQUIRE(isAllGmpMemoryFreed_resetIfNot());
}

#ifndef NDEBUG
TEST_CASE( "memoiseIntNodeFromSamePoolNoCopy - different pool" ) {
    __mpz_struct val = makeBigInt(5);

    NodePool pool1;
    const auto& node = Integer::createIntWithOwnership(val, pool1);

    NodePool pool2;
    REQUIRE_THROWS(Integer::memoiseIntNodeFromSamePoolWithOwnership(node, pool2));
}
#endif

TEST_CASE( "memoiseIntWithReference" ){
    __mpz_struct val = makeBigInt(5);

    {
        NodePool pool;
        const auto& node = BigIntegerNode::downcast(
            Integer::memoiseIntWithReference(val, pool));
        REQUIRE(node.payload._mp_d[0] == 5);
        REQUIRE(node.payload._mp_d == val._mp_d);
    }

    // Value can be read when lifetime of pool expires because
    // big int was not freed.
    REQUIRE(val._mp_d[0] == 5);

    // All memory is freed
    mpz_clear(&val);
    LEAK_CHECK_REQUIRE(isAllGmpMemoryFreed_resetIfNot());
}

TEST_CASE( "memoiseIntWithOwnership - big arg, small path" ) {
    __mpz_struct val;
    mpz_init_set_u64(&val, std::numeric_limits<uint64_t>::max());

    {
        NodePool pool;
        const auto& node_with_orig = Integer::memoiseIntWithOwnership(val, pool);
        REQUIRE(NativeIntegerNode::downcast(node_with_orig).payload == std::numeric_limits<uint64_t>::max());

        // Memoised value is retrieved for subsequent lookups
        __mpz_struct val2;
        mpz_init_set_u64(&val2, std::numeric_limits<uint64_t>::max());
        REQUIRE(Integer::memoiseIntWithOwnership(val2, pool) == node_with_orig);

        REQUIRE(Integer::memoiseIntPositive(std::numeric_limits<uint64_t>::max(), pool) == node_with_orig);

        // Different value is memoised
        __mpz_struct val3;
        mpz_init_set_u64(&val3, std::numeric_limits<uint64_t>::max()-1);
        REQUIRE(Integer::memoiseIntWithOwnership(val3, pool) != node_with_orig);
    }

    // Allocated big int memory was claimed by the NodePool and freed on deletion
    LEAK_CHECK_REQUIRE(isAllGmpMemoryFreed_resetIfNot());
}

TEST_CASE( "memoiseIntNodeWithCopy - big arg, small path" ) {
    __mpz_struct val;
    mpz_init_set_u64(&val, std::numeric_limits<uint64_t>::max());
    const NativeIntegerNode* node_with_copy = nullptr;

    __mpz_struct val2;
    mpz_init_set_u64(&val2, std::numeric_limits<uint64_t>::max());

    {
        NodePool outer_pool;
        {
            NodePool inner_pool;
            const auto& node = NativeIntegerNode::downcast(
                Integer::memoiseIntWithOwnership(val, inner_pool));
            // val is freed

            node_with_copy = &NativeIntegerNode::downcast(
                Integer::memoisePositiveIntNodeWithCopy(node, outer_pool));
            REQUIRE(node_with_copy != &node);

            // Memoised value is retrieved for subsequent lookups
            REQUIRE(&Integer::memoiseIntWithOwnership(val2, outer_pool) == &node_with_copy->metadata);
            REQUIRE(&Integer::memoiseIntPositive(std::numeric_limits<uint64_t>::max(), outer_pool) == node_with_copy);
        }

        // Value can be read when lifetime of original expires because
        // it was copied to outer context
        REQUIRE(node_with_copy->payload == std::numeric_limits<uint64_t>::max());
    }

    // All memory is freed
    LEAK_CHECK_REQUIRE(isAllGmpMemoryFreed_resetIfNot());
}
