#include "ki_cas_node_unary.h"

#include "ki_cas_node_pool.h"

namespace KiCAS2 {

namespace Node {

template<Type type>
const UnaryNode& Unary::createUnary(const Metadata& child, NodePool& pool) {
    ASSERT(isUnary(type));

    void* ptr = pool.mem.allocate(sizeof(UnaryNode));
    const UnaryNode& node = *new (ptr) UnaryNode(pool.num_nodes++, type, child);
    REGISTER_NODE(pool, node);

    return node;
}

template<Type type>
const UnaryNode& Unary::memoiseUnary(const Metadata& child, NodePool& pool) {
    ASSERT(isUnary(type));

    const auto& [it, inserted] = pool.unary_manager.memoised.insert({
        UnaryNodeKey(type, child), nullptr});
    if(inserted) it->second = &createUnary<type>(child, pool);
    return *it->second;
}

template<Type type>
const UnaryNode& Unary::memoiseUnaryNodeFromSamePoolNoCopy(
        const UnaryNode& node,
        NodePool& pool) {
    ASSERT(isUnary(type));
    ASSERT(node.metadata.type == type);
    ASSERT(pool.containsNode(node));

    const auto& [it, inserted] = pool.unary_manager.memoised.insert({
        UnaryNodeKey(type, node.child), &node});
    return *it->second;
}

#include "ki_cas_constexpr_memoised_node_codegen_unary_instantiations.inc"

}  // namespace Node

}  // namespace KiCAS2
