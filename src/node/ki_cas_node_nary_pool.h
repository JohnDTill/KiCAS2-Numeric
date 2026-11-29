#ifndef KI_CAS_NODE_NARY_POOL_H
#define KI_CAS_NODE_NARY_POOL_H

#include "ki_cas_node_nary.h"
#include "ki_cas_node_set.h"
#include "ki_cas_test_hooks.h"

#include <span>
#include <vector>

namespace KiCAS2 {

namespace Node {

struct NodeScratchSpace;

#ifndef NDEBUG
bool areArgsUnique(
    std::span<const Metadata* const> kids,
    std::vector<NodeScratchSpace>& scratch) noexcept;
#endif

struct NaryNodeKey {
    Type type;
    std::span<const Metadata* const> kids;
};

struct NaryHashOrdered {
    size_t operator()(NaryNodeKey a) const NOEXCEPT_IN_RELEASE {
        ASSERT(isNaryOrdered(a.type));
        size_t hash = hashU64(a.type);
        for(auto kid : a.kids){
            hash = (hash << 7) ^ (hash >> 4);
            hash ^= hashPtr(kid);
        }
        return hash;
    }

    size_t operator()(const NaryNode* a) const NOEXCEPT_IN_RELEASE {
        return (*this)(NaryNodeKey{a->metadata.type, std::span(a->args, a->nargs)});
    }
};

struct NaryEqualityOrdered {
    bool operator()(NaryNodeKey a, NaryNodeKey b) const NOEXCEPT_IN_RELEASE {
        ASSERT(a.kids.size() >= 2);
        ASSERT(b.kids.size() >= 2);
        return a.type == b.type &&
               a.kids.size() == b.kids.size() &&
               a.kids[0] == b.kids[0] &&
               a.kids[1] == b.kids[1] &&
               std::equal(a.kids.begin()+2, a.kids.end(), b.kids.begin()+2);
    }

    bool operator()(const NaryNode* a, const NaryNode* b) const NOEXCEPT_IN_RELEASE {
        return (*this)(NaryNodeKey{a->metadata.type, std::span(a->args, a->nargs)},
                       NaryNodeKey{b->metadata.type, std::span(b->args, b->nargs)});
    }
    bool operator()(const NaryNode* a, NaryNodeKey b) const NOEXCEPT_IN_RELEASE {
        return (*this)(NaryNodeKey{a->metadata.type, std::span(a->args, a->nargs)}, b);
    }
    bool operator()(NaryNodeKey a, const NaryNode* b) const NOEXCEPT_IN_RELEASE {
        return (*this)(a, NaryNodeKey{b->metadata.type, std::span(b->args, b->nargs)});
    }
};

struct NaryHashUnordered {
    size_t operator()(NaryNodeKey a) const NOEXCEPT_IN_RELEASE {
        ASSERT(isNaryUnordered(a.type));
        size_t hash = hashU64(a.type);
        for(auto child : a.kids)
            hash ^= hashPtr(child);
        return hash;
    }

    size_t operator()(const NaryNode* a) const NOEXCEPT_IN_RELEASE {
        return (*this)(NaryNodeKey{a->metadata.type, std::span(a->args, a->nargs)});
    }
};

struct NaryEqualityUnordered {
    using is_transparent = void;

    std::vector<NodeScratchSpace>* scratch;

    explicit NaryEqualityUnordered(std::vector<NodeScratchSpace>& s) noexcept : scratch(&s) {}

    bool operator()(NaryNodeKey a, NaryNodeKey b) const NOEXCEPT_IN_RELEASE;
    bool operator()(const NaryNode* a, const NaryNode* b) const NOEXCEPT_IN_RELEASE {
        return (*this)(NaryNodeKey{a->metadata.type, std::span(a->args, a->nargs)},
                       NaryNodeKey{b->metadata.type, std::span(b->args, b->nargs)});
    }
    bool operator()(const NaryNode* a, NaryNodeKey b) const NOEXCEPT_IN_RELEASE {
        return (*this)(NaryNodeKey{a->metadata.type, std::span(a->args, a->nargs)}, b);
    }
    bool operator()(NaryNodeKey a, const NaryNode* b) const NOEXCEPT_IN_RELEASE {
        return (*this)(a, NaryNodeKey{b->metadata.type, std::span(b->args, b->nargs)});
    }
};

#ifdef SUPPORT_NONUNIQUE_UNSORTED
struct NaryEqualityUnorderedNonunique {
    using is_transparent = void;

    std::vector<NodeScratchSpace>* scratch;

    explicit NaryEqualityUnorderedNonunique(std::vector<NodeScratchSpace>& s) noexcept : scratch(&s) {}

    bool operator()(NaryNodeKey a, NaryNodeKey b) const NOEXCEPT_IN_RELEASE;
    bool operator()(const NaryNode* a, const NaryNode* b) const NOEXCEPT_IN_RELEASE {
        return (*this)(NaryNodeKey{a->metadata.type, std::span(a->args, a->nargs)},
                       NaryNodeKey{b->metadata.type, std::span(b->args, b->nargs)});
    }
    bool operator()(const NaryNode* a, NaryNodeKey b) const NOEXCEPT_IN_RELEASE {
        return (*this)(NaryNodeKey{a->metadata.type, std::span(a->args, a->nargs)}, b);
    }
    bool operator()(NaryNodeKey a, const NaryNode* b) const NOEXCEPT_IN_RELEASE {
        return (*this)(a, NaryNodeKey{b->metadata.type, std::span(b->args, b->nargs)});
    }
};
#endif

/// Memory management specifically for n-ary nodes, to be included in wider pool
struct NodePoolNaryManager {
    NodeSet<NaryNode, NaryHashOrdered, NaryEqualityOrdered> memoised_ordered;
    NodeSet<NaryNode, NaryHashUnordered, NaryEqualityUnordered> memoised_unordered;

    #ifdef SUPPORT_NONUNIQUE_UNSORTED
    NodeSet<NaryNode, NaryHashUnordered, NaryEqualityUnorderedNonunique> memoised_unordered_nonunique;
    #endif

    explicit NodePoolNaryManager(std::vector<NodeScratchSpace>& scratch)
        : memoised_unordered(NaryHashUnordered{}, NaryEqualityUnordered{scratch})
    #ifdef SUPPORT_NONUNIQUE_UNSORTED
        , memoised_unordered_nonunique(NaryHashUnordered{}, NaryEqualityUnorderedNonunique{scratch})
    #endif
    {}
};

}  // namespace Node

}  // namespace KiCAS2

#endif  // #ifndef KI_CAS_NODE_NARY_POOL_H
