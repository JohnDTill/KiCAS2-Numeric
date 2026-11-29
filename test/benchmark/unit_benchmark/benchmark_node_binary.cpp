#include <catch2/catch_test_macros.hpp>
#include <catch2/benchmark/catch_benchmark.hpp>

#include "ki_cas_node_binary.h"
#include "ki_cas_node_pool.h"

#include "ki_cas_node_integers.h"

using namespace KiCAS2::Node;

static constexpr const Metadata& _2 = Integer::getStaticMemoisedPositive(2);
static constexpr const Metadata& _3 = Integer::getStaticMemoisedPositive(3);

TEST_CASE("Binary") {
    BENCHMARK_ADVANCED( "Binary - Create" )(Catch::Benchmark::Chronometer meter) {
        NodePool pool;
        meter.measure([&](){
            for(size_t i = 0; i <= 100; i++)
                Binary::createBinary<TypeScalarPower>(_2, _3, pool);
        });
    };

    BENCHMARK_ADVANCED( "Binary - Memoise - new" )(Catch::Benchmark::Chronometer meter) {
        NodePool pool;
        meter.measure([&](){
            for(size_t i = 0; i <= 100; i++)
                Binary::memoiseBinary<TypeScalarPower>(Integer::getStaticMemoisedPositive(i), _3, pool);
            pool.binary_manager.memoised.clear();
        });
    };

    BENCHMARK_ADVANCED( "Binary - Memoise - existing" )(Catch::Benchmark::Chronometer meter) {
        NodePool pool;
        for(size_t i = 0; i <= 100; i++)
            Binary::memoiseBinary<TypeScalarPower>(Integer::getStaticMemoisedPositive(i), _3, pool);

        meter.measure([&](){
            for(size_t i = 0; i <= 100; i++)
                Binary::memoiseBinary<TypeScalarPower>(Integer::getStaticMemoisedPositive(i), _3, pool);
        });
    };
}
