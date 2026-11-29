#ifndef KI_CAS_NODE_INTEGERS_POOL_H
#define KI_CAS_NODE_INTEGERS_POOL_H

#include "ki_cas_node_integers.h"
#include "ki_cas_test_hooks.h"

#include <ankerl/unordered_dense.h>
#include <cinttypes>
#include <gmp.h>
#include <vector>

namespace KiCAS2 {

namespace Node {

struct NativeIntKey {
    uint64_t payload;
    Type type;
};

struct NativeIntHash {
    using is_transparent = void;
    using is_avalanching = void;

    size_t operator()(const NativeIntegerNode* a) const noexcept {
        return ankerl::unordered_dense::hash<uint64_t>{}(
            a->payload ^ (static_cast<uint64_t>(a->metadata.type) << 48));
    }

    size_t operator()(NativeIntKey a) const noexcept {
        return ankerl::unordered_dense::hash<uint64_t>{}(
            a.payload ^ (static_cast<uint64_t>(a.type) << 48));
    }
};

struct NativeIntEquality {
    using is_transparent = void;

    bool operator()(const NativeIntegerNode* a, const NativeIntegerNode* b) const noexcept {
        return a->payload == b->payload && a->metadata.type == b->metadata.type;
    }

    bool operator()(const NativeIntegerNode* a, NativeIntKey b) const noexcept {
        return a->payload == b.payload && a->metadata.type == b.type;
    }

    bool operator()(NativeIntKey a, const NativeIntegerNode* b) const noexcept {
        return a.payload == b->payload && a.type == b->metadata.type;
    }
};

struct mpzHash {
    using is_transparent = void;

    size_t operator()(const __mpz_struct* a) const NOEXCEPT_IN_RELEASE;
    size_t operator()(const BigIntegerNode* a) const NOEXCEPT_IN_RELEASE {
        return (*this)(&a->payload);
    }
};

struct mpzEquality {
    using is_transparent = void;

    bool operator()(const __mpz_struct* a, const __mpz_struct* b) const NOEXCEPT_IN_RELEASE;
    bool operator()(const BigIntegerNode* a, const BigIntegerNode* b) const NOEXCEPT_IN_RELEASE {
        return (*this)(&a->payload, &b->payload);
    }
    bool operator()(const BigIntegerNode* a, const __mpz_struct* b) const NOEXCEPT_IN_RELEASE {
        return (*this)(&a->payload, b);
    }
    bool operator()(const __mpz_struct* a, const BigIntegerNode* b) const NOEXCEPT_IN_RELEASE {
        return (*this)(a, &b->payload);
    }
};

/// Memory management specifically for integers, to be included in wider pool
struct NodePoolIntManager {
    std::vector<__mpz_struct*> to_free;  // Big numbers which have been dynamically allocated
    ankerl::unordered_dense::set<const NativeIntegerNode*, NativeIntHash, NativeIntEquality> memoised_native;
    ankerl::unordered_dense::set<const BigIntegerNode*, mpzHash, mpzEquality> memoised_big;
    ~NodePoolIntManager() noexcept;  // Free the big numbers
};

}  // namespace Node

}  // namespace KiCAS2

#endif  // #ifndef KI_CAS_NODE_INTEGERS_POOL_H
