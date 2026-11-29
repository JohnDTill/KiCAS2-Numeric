#include <catch2/catch_test_macros.hpp>

#include "ki_cas_boolean_algebra.h"
#include "ki_cas_node_pool.h"

#include "ki_cas_node_symbol.h"

using namespace KiCAS2;
using namespace KiCAS2::Node;

TEST_CASE( "Logical Not" ) {
    NodePool pool;
    REQUIRE(logicalNot(TRUE, pool) == FALSE);
    REQUIRE(logicalNot(FALSE, pool) == TRUE);

    std::string x("x");
    const SymbolNode& symbol = Symbol::createSymbol(x, pool);
    REQUIRE(logicalNot(logicalNot(symbol, pool), pool) == symbol);
}
