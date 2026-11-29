#ifndef KI_CAS_NODE_BINARY_POOL_H
#define KI_CAS_NODE_BINARY_POOL_H

#include "ki_cas_test_hooks.h"

#include "ki_cas_node_template.h"
#include <ankerl/unordered_dense.h>

namespace KiCAS2 {

namespace Node {

struct BinaryNode;  // Forward declaration of binary node

struct BinaryNodeKey {
    Type type;
    const Metadata& lhs;
    const Metadata& rhs;

    BinaryNodeKey(Type type, const Metadata& lhs, const Metadata& rhs) NOEXCEPT_IN_RELEASE;
};

struct BinaryHash {
    size_t operator()(BinaryNodeKey a) const NOEXCEPT_IN_RELEASE;
};

struct BinaryEquality {
    bool operator()(BinaryNodeKey a, BinaryNodeKey b) const NOEXCEPT_IN_RELEASE;
};

/// Memory management specifically for binary nodes, to be included in wider pool
struct NodePoolBinaryManager {
    ankerl::unordered_dense::map<
        BinaryNodeKey, const BinaryNode*, BinaryHash, BinaryEquality> memoised;
};

}  // namespace Node

}  // namespace KiCAS2

#endif  // #ifndef KI_CAS_NODE_BINARY_POOL_H
