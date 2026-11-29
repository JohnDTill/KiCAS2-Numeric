#include "ki_cas_node_nary.h"

#include "ki_cas_node_pool.h"

namespace KiCAS2 {

namespace Node {

#ifndef NDEBUG
static bool areKidsInPool(std::span<const Metadata* const> kids, NodePool& pool){
    for(auto kid : kids) if(!pool.containsNode(*kid)) return false;
    return true;
}
#endif

NaryNode::NaryNode(
    size_t node_index, Type type, std::span<const Metadata* const> kids) NOEXCEPT_IN_RELEASE
    : metadata(Metadata(node_index, type)), nargs(kids.size()) {
    ASSERT(isNary(type));
    for(size_t i = nargs; i-->0;) args[i] = kids[i];
}

std::span<const Metadata* const> NaryNode::kids() const noexcept {
    return std::span(args, nargs);
}

const Metadata& NaryNode::front() const NOEXCEPT_IN_RELEASE {
    ASSERT(nargs >= 1);
    return *args[0];
}

std::span<const Metadata* const> NaryNode::kidsFrom2nd() const NOEXCEPT_IN_RELEASE {
    ASSERT(nargs >= 1);
    return std::span(args+1, nargs-1);
}

const Metadata& NaryNode::second() const NOEXCEPT_IN_RELEASE {
    ASSERT(nargs >= 2);
    return *args[1];
}

std::span<const Metadata* const> NaryNode::kidsFrom3rd() const NOEXCEPT_IN_RELEASE {
    ASSERT(nargs >= 2);
    return std::span(args+2, nargs-2);
}

template<Type type>
const NaryNode& Nary::createNary(std::span<const Metadata* const> kids, NodePool& pool) {
    ASSERT(isNary(type));

    void* ptr = pool.mem.allocate(
        sizeof(NaryNode) + sizeof(const Metadata*)*kids.size());
    const NaryNode& node = *new (ptr) NaryNode(pool.num_nodes++, type, kids);
    REGISTER_NODE(pool, node);

    return node;
}

template<Type type>
const NaryNode& Nary::memoiseNaryOrdered(std::span<const Metadata* const> kids, NodePool& pool) {
    ASSERT(isNaryOrdered(type));
    ASSERT(areKidsInPool(kids, pool));

    const auto& [it, inserted] = pool.nary_manager.memoised_ordered.insert({
        NaryNodeOrderedKey(type, kids), nullptr});
    if(inserted) it->second = &createNary<type>(kids, pool);
    return *it->second;
}

template<Type type>
const NaryNode& Nary::memoiseNaryUnordered(std::span<const Metadata* const> kids, NodePool& pool) {
    ASSERT(isNaryUnordered(type));
    ASSERT(areKidsInPool(kids, pool));
    ASSERT(areArgsUnique(kids, pool.scratchSpace()));

    const auto& [it, inserted] = pool.nary_manager.memoised_unordered.insert({
        NaryNodeUnorderedKey(type, kids, pool.scratchSpace()), nullptr});
    if(inserted) it->second = &createNary<type>(kids, pool);
    return *it->second;
}

template<Type type>
const NaryNode& Nary::memoiseNaryNodeFromSamePoolNoCopyOrdered(
    const NaryNode& node,
    NodePool& pool) {
    ASSERT(isNaryOrdered(type));
    ASSERT(node.metadata.type == type);
    ASSERT(pool.containsNode(node));

    const auto& [it, inserted] = pool.nary_manager.memoised_ordered.insert({
        NaryNodeOrderedKey(type, node.kids()), &node});
    return *it->second;
}

template<Type type>
const NaryNode& Nary::memoiseNaryNodeFromSamePoolNoCopyUnordered(
    const NaryNode& node,
    NodePool& pool) {
    ASSERT(isNaryUnordered(type));
    ASSERT(node.metadata.type == type);
    ASSERT(pool.containsNode(node));

    const auto& [it, inserted] = pool.nary_manager.memoised_unordered.insert({
        NaryNodeUnorderedKey(type, node.kids(), pool.scratchSpace()), &node});
    return *it->second;
}

#ifdef SUPPORT_NONUNIQUE_UNSORTED
template<Type type>
const NaryNode& Nary::memoiseNaryUnorderedNonunique(std::span<const Metadata* const> kids, NodePool& pool) {
    ASSERT(isNaryUnordered(type));
    ASSERT(areKidsInPool(kids, pool));

    // EVENTUALLY: shouldn't these be type restricted as appropriate, so you don't mix
    // up unique and non-unique canonicalisation for a type?
    const auto& [it, inserted] = pool.nary_manager.memoised_unordered_nonunique.insert({
        NaryNodeUnorderedKey(type, kids, pool.scratchSpace()), nullptr});
    if(inserted) it->second = &createNary<type>(kids, pool);
    return *it->second;
}

template<Type type>
const NaryNode& Nary::memoiseNaryNodeFromSamePoolNoCopyUnorderedNonunique(
    const NaryNode& node,
    NodePool& pool) {
    ASSERT(isNaryUnordered(type));
    ASSERT(node.metadata.type == type);
    ASSERT(pool.containsNode(node));

    const auto& [it, inserted] = pool.nary_manager.memoised_unordered_nonunique.insert({
        NaryNodeUnorderedKey(type, node.kids(), pool.scratchSpace()), &node});
    return *it->second;
}

#endif

#include "ki_cas_constexpr_memoised_node_codegen_nary_instantiations.inc"

}  // namespace Node

}  // namespace KiCAS2
