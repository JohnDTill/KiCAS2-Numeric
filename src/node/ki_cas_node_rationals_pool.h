#ifndef KI_CAS_NODE_RATIONALS_POOL_H
#define KI_CAS_NODE_RATIONALS_POOL_H

#include "ki_cas_test_hooks.h"

#include <ankerl/unordered_dense.h>
#include <flint/fmpq.h>

namespace KiCAS2 {

namespace Node {

struct NativeRationalNode;  // Forward declaration of native rational node
struct BigRationalNode;  // Forward declaration of big rational node

struct mpqHash {
    size_t operator()(const __mpq_struct* a) const NOEXCEPT_IN_RELEASE;
};

struct mpqEquality {
    bool operator()(const __mpq_struct* a, const __mpq_struct* b) const NOEXCEPT_IN_RELEASE;
};

/// Memory management specifically for integers, to be included in wider pool
struct NodePoolRationalManager {
    ankerl::unordered_dense::map<std::pair<uint64_t, uint64_t>, const NativeRationalNode*> memoised_native_pos;
    ankerl::unordered_dense::map<std::pair<uint64_t, uint64_t>, const NativeRationalNode*> memoised_native_neg;
    ankerl::unordered_dense::map<const __mpq_struct*, const BigRationalNode*, mpqHash, mpqEquality> memoised;
};

}  // namespace Node

}  // namespace KiCAS2

#endif  // #ifndef KI_CAS_NODE_RATIONALS_POOL_H
