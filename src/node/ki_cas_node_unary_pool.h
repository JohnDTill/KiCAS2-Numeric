#ifndef KI_CAS_NODE_UNARY_POOL_H
#define KI_CAS_NODE_UNARY_POOL_H

#include "ki_cas_test_hooks.h"

#include "ki_cas_node_template.h"
#include <ankerl/unordered_dense.h>

namespace KiCAS2 {

namespace Node {

struct UnaryNode;  // Forward declaration of unary node

struct UnaryNodeKey {
    Type type;
    const Metadata& child;

    UnaryNodeKey(Type type, const Metadata& child) NOEXCEPT_IN_RELEASE;
};

struct UnaryHash {
    size_t operator()(UnaryNodeKey a) const NOEXCEPT_IN_RELEASE;
};

struct UnaryEquality {
    bool operator()(UnaryNodeKey a, UnaryNodeKey b) const NOEXCEPT_IN_RELEASE;
};

/// Memory management specifically for unary nodes, to be included in wider pool
struct NodePoolUnaryManager {
    ankerl::unordered_dense::map<
        UnaryNodeKey, const UnaryNode*, UnaryHash, UnaryEquality> memoised;
};

}  // namespace Node

}  // namespace KiCAS2

#endif  // #ifndef KI_CAS_NODE_UNARY_POOL_H
