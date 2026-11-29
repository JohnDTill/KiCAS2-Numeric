cmake_minimum_required(VERSION 3.5)

project(ki_cas_numeric VERSION 0.0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(FLINT_ROOT "${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}")
include_directories("${FLINT_ROOT}/include")
link_directories("${FLINT_ROOT}/lib")

find_package(PkgConfig REQUIRED)
pkg_check_modules(gmp REQUIRED IMPORTED_TARGET gmp mpfr)
find_package(Threads REQUIRED)

set(INC ${CMAKE_CURRENT_SOURCE_DIR}/include)
set(META ${CMAKE_CURRENT_SOURCE_DIR}/meta)
set(SRC ${CMAKE_CURRENT_SOURCE_DIR}/src)

include_directories(${INC})
include_directories(${SRC})
include_directories(${SRC}/external)
include_directories(${SRC}/generated)
include_directories(${INC}/node)
include_directories(${SRC}/node)
include_directories(${INC}/numeric)
include_directories(${INC}/printing)
include_directories(${INC}/symbolic)
include_directories(${SRC}/symbolic)

set(SRC_FILES
    ${SRC}/arch_macros.h
    ${SRC}/node/ki_cas_node_binary.cpp
    ${INC}/node/ki_cas_node_binary.h
    ${SRC}/node/ki_cas_node_binary_pool.cpp
    ${SRC}/node/ki_cas_node_binary_pool.h
    ${SRC}/node/ki_cas_node_floats.cpp
    ${INC}/node/ki_cas_node_floats.h
    ${SRC}/node/ki_cas_node_integers.cpp
    ${INC}/node/ki_cas_node_integers.h
    ${SRC}/node/ki_cas_node_integers_pool.cpp
    ${SRC}/node/ki_cas_node_integers_pool.h
    ${SRC}/node/ki_cas_node_nary.cpp
    ${INC}/node/ki_cas_node_nary.h
    ${SRC}/node/ki_cas_node_nary_pool.cpp
    ${SRC}/node/ki_cas_node_nary_pool.h
    ${SRC}/node/ki_cas_node_pool.cpp
    ${SRC}/node/ki_cas_node_pool.h
    ${SRC}/node/ki_cas_node_set.h
    ${SRC}/node/ki_cas_node_rationals.cpp
    ${INC}/node/ki_cas_node_rationals.h
    ${SRC}/node/ki_cas_node_rationals_pool.cpp
    ${SRC}/node/ki_cas_node_rationals_pool.h
    ${SRC}/node/ki_cas_node_scratch_space.h
    ${SRC}/node/ki_cas_node_stack.cpp
    ${SRC}/node/ki_cas_node_stack.h
    ${SRC}/node/ki_cas_node_symbol.cpp
    ${INC}/node/ki_cas_node_symbol.h
    ${INC}/node/ki_cas_node_template.h
    ${SRC}/node/ki_cas_node_unary.cpp
    ${INC}/node/ki_cas_node_unary.h
    ${SRC}/node/ki_cas_node_unary_pool.cpp
    ${SRC}/node/ki_cas_node_unary_pool.h
    ${SRC}/numeric/ki_cas_big_num_wrapper.cpp
    ${INC}/numeric/ki_cas_big_num_wrapper.h
    ${SRC}/numeric/ki_cas_native_float.cpp
    ${INC}/numeric/ki_cas_native_float.h
    ${SRC}/numeric/ki_cas_native_integer.cpp
    ${INC}/numeric/ki_cas_native_integer.h
    ${SRC}/numeric/ki_cas_native_rational.cpp
    ${INC}/numeric/ki_cas_native_rational.h
    ${SRC}/printing/ki_cas_printer.cpp
    ${INC}/printing/ki_cas_printer.h
    ${SRC}/symbolic/ki_cas_boolean_algebra.cpp
    ${INC}/symbolic/ki_cas_boolean_algebra.h
    ${SRC}/ki_cas_test_hooks.h
    ${INC}/ki_cas_typesetting_flags.h
)

add_custom_target(
    ki_cas_numeric_lib_codegen ALL
    COMMAND python3 generate_constexpr_memoised_nodes.py
    WORKING_DIRECTORY ${META}
    COMMENT "Performing codegen"
)

add_library(ki_cas_numeric_lib STATIC ${SRC_FILES})
add_dependencies(ki_cas_numeric_lib ki_cas_numeric_lib_codegen)

include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/VerifyDynamicLinking.cmake)
verify_dynamic_libraries(LIBS flint gmp mpfr HINTS ${gmp_LIBRARY_DIRS} "${FLINT_ROOT}/lib")
target_link_libraries(ki_cas_numeric_lib PUBLIC PkgConfig::gmp "${flint_DYNAMIC_LIBRARY}")
target_link_libraries(ki_cas_numeric_lib PRIVATE Threads::Threads)

add_library(KiCAS2::Numeric ALIAS ki_cas_numeric_lib)
target_include_directories(ki_cas_numeric_lib
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

# Testing setup
if(PROJECT_IS_TOP_LEVEL)
find_package(Catch2 CONFIG REQUIRED)

ADD_DEFINITIONS(-DSUPPORT_NONUNIQUE_UNSORTED)

ADD_DEFINITIONS(-DTEST_GMP_LEAKS)
OPTION(DO_NOT_TEST_GMP_LEAKS OFF)
IF(${DO_NOT_TEST_GMP_LEAKS})
    REMOVE_DEFINITIONS(-DTEST_GMP_LEAKS)
ENDIF(${DO_NOT_TEST_GMP_LEAKS})

OPTION(CONFIRM_32BIT OFF)
IF(${CONFIRM_32BIT})
    ADD_DEFINITIONS(-DCONFIRM_32BIT_COMPILATION)
ENDIF(${CONFIRM_32BIT})

enable_testing()
add_executable(Tests
    test/unittest/test_big_num_wrapper.cpp
    test/unittest/test_native_float.cpp
    test/unittest/test_native_integer.cpp
    test/unittest/test_native_rational.cpp
    test/unittest/test_node_constants.cpp
    test/unittest/test_node_floats.cpp
    test/unittest/test_node_integers.cpp
    test/unittest/test_node_rationals.cpp
    test/unittest/test_node_unary.cpp
    test/unittest/test_node_binary.cpp
    test/unittest/test_node_nary.cpp
    test/unittest/test_printer.cpp
    test/unittest/test_boolean_algebra.cpp
)
target_compile_definitions(Tests PRIVATE TEST_BUILD)
target_include_directories(Tests PUBLIC src)
target_link_libraries(Tests PRIVATE ki_cas_numeric_lib Catch2::Catch2WithMain)
add_test(NAME Tests COMMAND Tests)

# Benchmark setup
add_executable(Benchmarks
    test/benchmark/unit_benchmark/benchmark_big_num_wrapper.cpp
    test/benchmark/unit_benchmark/benchmark_native_integer.cpp
    test/benchmark/unit_benchmark/benchmark_native_rational.cpp
    test/benchmark/unit_benchmark/benchmark_node_floats.cpp
    test/benchmark/unit_benchmark/benchmark_node_integers.cpp
    test/benchmark/unit_benchmark/benchmark_node_rationals.cpp
    test/benchmark/unit_benchmark/benchmark_node_unary.cpp
    test/benchmark/unit_benchmark/benchmark_node_binary.cpp
    test/benchmark/unit_benchmark/benchmark_node_nary.cpp
    test/benchmark/unit_benchmark/benchmark_printer.cpp
)
target_compile_definitions(Benchmarks PRIVATE TEST_BUILD)
set_property(TARGET Benchmarks PROPERTY INTERPROCEDURAL_OPTIMIZATION OFF)
target_include_directories(Benchmarks PUBLIC src)
target_link_libraries(Benchmarks PRIVATE ki_cas_numeric_lib Catch2::Catch2WithMain)
endif(PROJECT_IS_TOP_LEVEL)
