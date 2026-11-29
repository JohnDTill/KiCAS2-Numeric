#ifndef KI_CAS_NODE_BINARY_POOL_H
#define KI_CAS_NODE_BINARY_POOL_H

#include "ki_cas_node_binary.h"
#include "ki_cas_test_hooks.h"

#include <ankerl/unordered_dense.h>

namespace KiCAS2 {

namespace Node {

struct BinaryNodeKey {
    Type type;
    const Metadata& lhs;
    const Metadata& rhs;

    BinaryNodeKey(Type type, const Metadata& lhs, const Metadata& rhs) NOEXCEPT_IN_RELEASE
        : type(type), lhs(lhs), rhs(rhs) {
        ASSERT(isBinaryOrdered(type));
    }
};

struct BinaryHash {
    using is_transparent = void;
    using is_avalanching = void;

    static size_t hashParts(Type type, const Metadata& lhs, const Metadata& rhs) noexcept {
        return ankerl::unordered_dense::hash<uint64_t>{}(
            (static_cast<uint64_t>(lhs.index) << 32) | rhs.index) ^ type;
    }

    size_t operator()(const BinaryNode* a) const noexcept {
        return hashParts(a->metadata.type, a->lhs, a->rhs);
    }

    size_t operator()(BinaryNodeKey a) const noexcept {
        return hashParts(a.type, a.lhs, a.rhs);
    }
};

struct BinaryEquality {
    using is_transparent = void;

    bool operator()(const BinaryNode* a, const BinaryNode* b) const noexcept {
        return a->metadata.type == b->metadata.type && &a->lhs == &b->lhs && &a->rhs == &b->rhs;
    }

    bool operator()(const BinaryNode* a, BinaryNodeKey b) const noexcept {
        return a->metadata.type == b.type && &a->lhs == &b.lhs && &a->rhs == &b.rhs;
    }

    bool operator()(BinaryNodeKey a, const BinaryNode* b) const noexcept {
        return a.type == b->metadata.type && &a.lhs == &b->lhs && &a.rhs == &b->rhs;
    }
};

/// Memory management specifically for binary nodes, to be included in wider pool
struct NodePoolBinaryManager {
    ankerl::unordered_dense::set<const BinaryNode*, BinaryHash, BinaryEquality> memoised;
};

}  // namespace Node

}  // namespace KiCAS2

#endif  // #ifndef KI_CAS_NODE_BINARY_POOL_H
