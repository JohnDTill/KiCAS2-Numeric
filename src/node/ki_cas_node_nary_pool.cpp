#include "ki_cas_node_nary_pool.h"

#include "ki_cas_node_scratch_space.h"

namespace KiCAS2 {

namespace Node {

#ifndef NDEBUG
bool areArgsUnique(
    std::span<const Metadata* const> kids,
    std::vector<NodeScratchSpace>& scratch) noexcept {
    for(auto kid : kids) scratch[kid->index].is_visited = false;

    for(auto kid : kids){
        bool& is_visited = scratch[kid->index].is_visited;
        if(is_visited) return false;
        is_visited = true;
    }

    return true;
}
#endif

NaryNodeOrderedKey::NaryNodeOrderedKey(
    Type type, std::span<const Metadata* const> kids) NOEXCEPT_IN_RELEASE
    : type(type), kids(kids) {
    ASSERT(isNaryOrdered(type));
}

NaryNodeUnorderedKey::NaryNodeUnorderedKey(
    Type type,
    std::span<const Metadata* const> kids,
    std::vector<NodeScratchSpace>& scratch) NOEXCEPT_IN_RELEASE
    : type(type), kids(kids), scratch(scratch) {
    ASSERT(isNaryUnordered(type));
}

size_t NaryHashOrdered::operator()(NaryNodeOrderedKey a) const NOEXCEPT_IN_RELEASE {
    ASSERT(isNaryOrdered(a.type));

    size_t hash = std::hash<size_t>{}(a.type);
    for(auto kid : a.kids){
        hash = (hash << 7) ^ (hash >> 4);
        hash ^= std::hash<const void*>{}(kid);
    }

    return hash;
}

bool NaryEqualityOrdered::operator()(
    NaryNodeOrderedKey a, NaryNodeOrderedKey b) const NOEXCEPT_IN_RELEASE {
    ASSERT(a.kids.size() >= 2);
    ASSERT(b.kids.size() >= 2);

    return a.type == b.type &&
           a.kids[0] == b.kids[0] &&
           a.kids[1] == b.kids[1] && std::equal(
           a.kids.begin()+2, a.kids.end(), b.kids.begin()+2, b.kids.end());
}

size_t NaryHashUnordered::operator()(NaryNodeUnorderedKey a) const NOEXCEPT_IN_RELEASE {
    ASSERT(isNaryUnordered(a.type));

    size_t hash = a.type;
    for(auto child : a.kids)
        hash ^= ankerl::unordered_dense::hash<const void*>{}(child);

    return hash;
}

bool NaryEqualityUnordered::operator()(
    NaryNodeUnorderedKey a, NaryNodeUnorderedKey b) const NOEXCEPT_IN_RELEASE {
    ASSERT(&a.scratch == &b.scratch);
    ASSERT(areArgsUnique(a.kids, a.scratch));
    ASSERT(areArgsUnique(b.kids, b.scratch));

    if(a.type != b.type || a.kids.size() != b.kids.size()) return false;
    for(auto kid : a.kids) a.scratch[kid->index].is_visited = true;
    for(auto kid : b.kids) a.scratch[kid->index].is_visited = false;
    for(auto kid : a.kids) if(a.scratch[kid->index].is_visited) return false;
    return true;
}

#ifdef SUPPORT_NONUNIQUE_UNSORTED
bool NaryEqualityUnorderedNonunique::operator()(
    NaryNodeUnorderedKey a, NaryNodeUnorderedKey b) const NOEXCEPT_IN_RELEASE {
    ASSERT(&a.scratch == &b.scratch);

    if(a.type != b.type || a.kids.size() != b.kids.size()) return false;
    for(auto kid : a.kids) a.scratch[kid->index].count = 0;
    for(auto kid : a.kids) a.scratch[kid->index].count++;
    for(auto kid : b.kids) a.scratch[kid->index].count--;
    for(auto kid : a.kids) if(a.scratch[kid->index].count != 0) return false;

    return true;
}

// EVENTUALLY: I am struggling to figure out the new paradigm
// You want things to be as general as possible, e.g. removing duplicates can operate on a span
// However, flattening needs some capacity to grow (to make existing items adjacent)

/// Modify a list inplace to remove duplicates.
/// This invalidates `args`, with the return value assuming its lifetime.
std::span<const Metadata*> removeDuplicatesInPlace(
    std::span<const Metadata*> args, std::vector<NodeScratchSpace>& scratch) noexcept {

    for(const Metadata* const node : args) scratch[node->index].is_visited = false;

    size_t num_removed = 0;
    for(size_t i = args.size(); i-->0;){
        const Metadata* const node = args[i];
        if(scratch[node->index].is_visited){
            num_removed++;
        }else{
            scratch[node->index].is_visited = true;
            args[i - num_removed] = node;
        }
    }

    return std::span(args.data(), args.size() - num_removed);
}

// EVENTUALLY: this list grows! This isn't just a span
// void Ctx::flatten(Op op, StackIndex frame_start) alloc_except {
//     for(StackIndex i = frameEndIndex(); i-->frame_start;){
//         NodeIndex child = stack[i];
//         if(getOp(child) != op) continue;
//         const auto child_args_begin = store.cbegin() + child + naryFirstChildOffset;
//         const auto child_args_end = child_args_begin + getNumChildren(child);
//         stack.erase(stack.begin() + i);
//         stack.insert(stack.begin() + i, child_args_begin, child_args_end);
//     }
// }

// void Ctx::flattenCommutative(Op op, StackIndex frame_start) alloc_except {
//     assert(isCommutative(op));
//     assert(frame_start <= stack.size());

//     for(StackIndex i = frameEndIndex(); i-->frame_start;){
//         NodeIndex child = stack[i];
//         if(getOp(child) != op) continue;
//         const auto child_args_begin = store.cbegin() + child + naryFirstChildOffset;
//         const auto child_args_end = child_args_begin + getNumChildren(child);
//         assert(getNumChildren(child) > 0);
//         stack[i] = *child_args_begin;  // Replace the flattened node with the first child
//         stack.insert(stack.end(), child_args_begin+1, child_args_end);  // Append subsequent children
//     }
// }

// template<size_t initial_val, void(ExactNumber::*op)(const ExactNumber&)>
// NodeIndex Ctx::numberFold(StackIndex frame_start) alloc_except {
//     ExactNumber product = initial_val;

//     for(StackIndex i = frameEndIndex(); i-->frame_start;){
//         NodeIndex n = stack[i];
//         if(!isNumber(getOp(n))) continue;

//         ExactNumber rhs;
//         setExactNumber(rhs, n);
//         removeArg(i);
//         (product.*op)(rhs);

//         // DO THIS: examining the op, populating the number, and doing the multiplication
//         // has us switching 3x more than we need to!
//     }

//     return memoiseExactNum(product);
// }

// NodeIndex Ctx::foldMulNumbers(StackIndex frame_start) alloc_except {
//     return numberFold<1, &ExactNumber::operator*=>(frame_start);
// }

// NodeIndex Ctx::foldAddNumbers(StackIndex frame_start) alloc_except {
//     return numberFold<0, &ExactNumber::operator+=>(frame_start);
// }

#endif

}  // namespace Node

}  // namespace KiCAS2
