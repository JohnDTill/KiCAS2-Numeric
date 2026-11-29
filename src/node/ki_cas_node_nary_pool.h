#ifndef KI_CAS_NODE_NARY_POOL_H
#define KI_CAS_NODE_NARY_POOL_H

#include "ki_cas_test_hooks.h"

#include "ki_cas_node_template.h"
#include <ankerl/unordered_dense.h>
#include <span>

namespace KiCAS2 {

namespace Node {

struct NaryNode;  // Forward declaration of n-ary node
struct NodeScratchSpace;

#ifndef NDEBUG
bool areArgsUnique(
    std::span<const Metadata* const> kids,
    std::vector<NodeScratchSpace>& scratch) noexcept;
#endif

struct NaryNodeOrderedKey {
    Type type;
    std::span<const Metadata* const> kids;

    NaryNodeOrderedKey(Type type, std::span<const Metadata* const> kids) NOEXCEPT_IN_RELEASE;
};

struct NaryNodeUnorderedKey {
    Type type;
    std::span<const Metadata* const> kids;
    std::vector<NodeScratchSpace>& scratch;

    NaryNodeUnorderedKey(
        Type type,
        std::span<const Metadata* const> kids,
        std::vector<NodeScratchSpace>& scratch) NOEXCEPT_IN_RELEASE;
};

struct NaryHashOrdered {
    size_t operator()(NaryNodeOrderedKey a) const NOEXCEPT_IN_RELEASE;
};

struct NaryEqualityOrdered {
    bool operator()(NaryNodeOrderedKey a, NaryNodeOrderedKey b) const NOEXCEPT_IN_RELEASE;
};

struct NaryHashUnordered {
    size_t operator()(NaryNodeUnorderedKey a) const NOEXCEPT_IN_RELEASE;
};

struct NaryEqualityUnordered {
    bool operator()(NaryNodeUnorderedKey a, NaryNodeUnorderedKey b) const NOEXCEPT_IN_RELEASE;
};

#ifdef SUPPORT_NONUNIQUE_UNSORTED
struct NaryEqualityUnorderedNonunique {
    bool operator()(NaryNodeUnorderedKey a, NaryNodeUnorderedKey b) const NOEXCEPT_IN_RELEASE;
};
#endif

/// Memory management specifically for n-ary nodes, to be included in wider pool
struct NodePoolNaryManager {
    ankerl::unordered_dense::map<
        NaryNodeOrderedKey,
        const NaryNode*,
        NaryHashOrdered,
        NaryEqualityOrdered> memoised_ordered;

    ankerl::unordered_dense::map<
        NaryNodeUnorderedKey,
        const NaryNode*,
        NaryHashUnordered,
        NaryEqualityUnordered> memoised_unordered;

    #ifdef SUPPORT_NONUNIQUE_UNSORTED
    ankerl::unordered_dense::map<
        NaryNodeUnorderedKey,
        const NaryNode*,
        NaryHashUnordered,
        NaryEqualityUnorderedNonunique> memoised_unordered_nonunique;
    #endif
};

}  // namespace Node

}  // namespace KiCAS2

#endif  // #ifndef KI_CAS_NODE_NARY_POOL_H
