#include <catch2/catch_test_macros.hpp>

#include "ki_cas_node_floats.h"
#include "ki_cas_node_pool.h"

#include "ki_cas_big_num_wrapper.h"
#include "ki_cas_node_rationals.h"

using namespace KiCAS2;
using namespace KiCAS2::Node;

TEST_CASE( "Basic float" ) {
    NodePool pool;

    const FloatingPoint val = 2.5;
    const auto& node = Float::createFloat(val, pool);
    REQUIRE(node.metadata.type == TypeFloat);
    REQUIRE(node.payload == val);

    REQUIRE(FloatNode::downcast(Float::memoiseFloat(val, pool)).payload == val);
    REQUIRE(FloatNode::downcast(Float::memoiseFloatNodeWithCopy(node, pool)).payload == val);
    REQUIRE(FloatNode::downcast(Float::memoiseFloatNodeFromSamePoolWithOwnership(node, pool)).payload == val);
}

TEST_CASE( "memoiseFloatNodeFromSamePoolWithOwnership" ) {
    NodePool pool1;
    const FloatingPoint val = 2.5;
    const auto& node = Float::createFloat(val, pool1);
    REQUIRE(&FloatNode::downcast(Float::memoiseFloatNodeFromSamePoolWithOwnership(node, pool1)) == &node);

    #ifndef NDEBUG
    NodePool pool2;
    REQUIRE_THROWS(Float::memoiseFloatNodeFromSamePoolWithOwnership(node, pool2));
    #endif
}
