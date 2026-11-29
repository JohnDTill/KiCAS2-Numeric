#ifndef KI_CAS_NODE_RATIONALS_POOL_H
#define KI_CAS_NODE_RATIONALS_POOL_H

#include "ki_cas_node_rationals.h"
#include "ki_cas_test_hooks.h"

#include <ankerl/unordered_dense.h>
#include <flint/fmpq.h>

namespace KiCAS2 {

namespace Node {

struct NativeRatKey {
    NativeRational payload;
    Type type;
};

struct NativeRatHash {
    using is_transparent = void;
    using is_avalanching = void;

    static size_t hashParts(uint64_t num, uint64_t den, Type type) noexcept {
        return ankerl::unordered_dense::hash<uint64_t>{}(num)
             ^ ankerl::unordered_dense::hash<uint64_t>{}(den ^ (static_cast<uint64_t>(type) << 48));
    }

    size_t operator()(const NativeRationalNode* a) const noexcept {
        return hashParts(a->payload.num, a->payload.den, a->metadata.type);
    }

    size_t operator()(NativeRatKey a) const noexcept {
        return hashParts(a.payload.num, a.payload.den, a.type);
    }
};

struct NativeRatEquality {
    using is_transparent = void;

    bool operator()(const NativeRationalNode* a, const NativeRationalNode* b) const noexcept {
        return a->payload.num == b->payload.num && a->payload.den == b->payload.den
            && a->metadata.type == b->metadata.type;
    }

    bool operator()(const NativeRationalNode* a, NativeRatKey b) const noexcept {
        return a->payload.num == b.payload.num && a->payload.den == b.payload.den
            && a->metadata.type == b.type;
    }

    bool operator()(NativeRatKey a, const NativeRationalNode* b) const noexcept {
        return a.payload.num == b->payload.num && a.payload.den == b->payload.den
            && a.type == b->metadata.type;
    }
};

struct mpqHash {
    using is_transparent = void;

    size_t operator()(const __mpq_struct* a) const NOEXCEPT_IN_RELEASE;
    size_t operator()(const BigRationalNode* a) const NOEXCEPT_IN_RELEASE {
        return (*this)(&a->payload);
    }
};

struct mpqEquality {
    using is_transparent = void;

    bool operator()(const __mpq_struct* a, const __mpq_struct* b) const NOEXCEPT_IN_RELEASE;
    bool operator()(const BigRationalNode* a, const BigRationalNode* b) const NOEXCEPT_IN_RELEASE {
        return (*this)(&a->payload, &b->payload);
    }
    bool operator()(const BigRationalNode* a, const __mpq_struct* b) const NOEXCEPT_IN_RELEASE {
        return (*this)(&a->payload, b);
    }
    bool operator()(const __mpq_struct* a, const BigRationalNode* b) const NOEXCEPT_IN_RELEASE {
        return (*this)(a, &b->payload);
    }
};

/// Memory management specifically for rationals, to be included in wider pool
struct NodePoolRationalManager {
    ankerl::unordered_dense::set<const NativeRationalNode*, NativeRatHash, NativeRatEquality> memoised_native;
    ankerl::unordered_dense::set<const BigRationalNode*, mpqHash, mpqEquality> memoised_big;
};

}  // namespace Node

}  // namespace KiCAS2

#endif  // #ifndef KI_CAS_NODE_RATIONALS_POOL_H
