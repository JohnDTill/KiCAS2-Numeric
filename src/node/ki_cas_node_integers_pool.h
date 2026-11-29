#ifndef KI_CAS_NODE_INTEGERS_POOL_H
#define KI_CAS_NODE_INTEGERS_POOL_H

#include "ki_cas_test_hooks.h"

#include <ankerl/unordered_dense.h>
#include <cinttypes>
#include <gmp.h>
#include <vector>

namespace KiCAS2 {

namespace Node {

struct NativeIntegerNode;  // Forward declaration of native integer node
struct BigIntegerNode;  // Forward declaration of big integer node

struct mpzHash {
    size_t operator()(const __mpz_struct* a) const NOEXCEPT_IN_RELEASE;
};

struct mpzEquality {
    bool operator()(const __mpz_struct* a, const __mpz_struct* b) const NOEXCEPT_IN_RELEASE;
};

/// Memory management specifically for integers, to be included in wider pool
struct NodePoolIntManager {
    std::vector<__mpz_struct*> to_free;  // Big numbers which have been dynamically allocated
    ankerl::unordered_dense::map<uint64_t, const NativeIntegerNode*> memoised_native_pos;
    ankerl::unordered_dense::map<uint64_t, const NativeIntegerNode*> memoised_native_neg;
    ankerl::unordered_dense::map<const __mpz_struct*, const BigIntegerNode*, mpzHash, mpzEquality> memoised_big;
    ~NodePoolIntManager() noexcept;  // Free the big numbers
};

}  // namespace Node

}  // namespace KiCAS2

#endif  // #ifndef KI_CAS_NODE_INTEGERS_POOL_H
