#include "ki_cas_node_nary_pool.h"

#include "ki_cas_node_scratch_space.h"

#include <cassert>
#include <limits>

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

bool NaryEqualityUnordered::operator()(
    NaryNodeKey a, NaryNodeKey b) const {
    if(a.type != b.type || a.kids.size() != b.kids.size()) return false;
    if(a.kids.size() == 2)
        return (a.kids[0] == b.kids[0] && a.kids[1] == b.kids[1])
            || (a.kids[0] == b.kids[1] && a.kids[1] == b.kids[0]);

    auto& s = *scratch;
    if(s.size() < *num_nodes) [[unlikely]] s.resize(*num_nodes);
    ASSERT(areArgsUnique(a.kids, s));
    ASSERT(areArgsUnique(b.kids, s));

    for(auto kid : a.kids) s[kid->index].is_visited = true;
    for(auto kid : b.kids) s[kid->index].is_visited = false;
    for(auto kid : a.kids) if(s[kid->index].is_visited) return false;
    return true;
}

#ifdef SUPPORT_NONUNIQUE_UNSORTED
bool NaryEqualityUnorderedNonunique::operator()(
    NaryNodeKey a, NaryNodeKey b) const {
    if(a.type != b.type || a.kids.size() != b.kids.size()) return false;
    if(a.kids.size() == 2)
        return (a.kids[0] == b.kids[0] && a.kids[1] == b.kids[1])
            || (a.kids[0] == b.kids[1] && a.kids[1] == b.kids[0]);

    // No overflow concerns because we'll never have that many child nodes
    assert(a.kids.size() < std::numeric_limits<uint16_t>::max());
    assert(b.kids.size() < std::numeric_limits<uint16_t>::max());

    auto& s = *scratch;
    if(s.size() < *num_nodes) [[unlikely]] s.resize(*num_nodes);

    for(auto kid : a.kids) s[kid->index].count = 0;
    for(auto kid : a.kids) s[kid->index].count++;
    for(auto kid : b.kids) s[kid->index].count--;
    for(auto kid : a.kids) if(s[kid->index].count != 0) return false;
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
