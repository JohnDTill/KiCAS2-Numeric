#include <catch2/catch_test_macros.hpp>
#include <catch2/benchmark/catch_benchmark.hpp>

#include "ki_cas_printer.h"

#include "ki_cas_node_integers.h"

using namespace KiCAS2::Node;

// 2^(1/2)  ⇒  √2  // Use typeset square root
// 2^(1/3)  ⇒  ∛2  // Use typeset n-root
// π + (-1)  ⇒  π - 1  // Institute subtraction
// 1 + -2*π  ⇒  1 - 2π  // Institute subtraction
// -1*π  ⇒  -π  // Remove leading negative
// 1 + -1*π  ⇒  1 - π  // Institute subtraction
// x * y^-1  ⇒ x/y ??? Option ???

// "signIdx" as field?

// TEST_CASE("TODO") {
//     BENCHMARK_ADVANCED( "TODO" )(Catch::Benchmark::Chronometer meter) {
//         meter.measure([&](){
//             // TODO
//         });
//     };
// }
