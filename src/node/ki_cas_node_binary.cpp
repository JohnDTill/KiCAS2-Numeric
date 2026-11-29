#include "ki_cas_node_binary.h"

#include "ki_cas_node_pool.h"

namespace KiCAS2 {

namespace Node {

template<Type type>
const BinaryNode& Binary::createBinary(const Metadata& lhs, const Metadata& rhs, NodePool& pool) {
    ASSERT(isBinary(type));

    void* ptr = pool.mem.allocate(sizeof(BinaryNode));
    const BinaryNode& node = *new (ptr) BinaryNode(pool.num_nodes++, type, lhs, rhs);
    REGISTER_NODE(pool, node);

    return node;
}

template<Type type>
const BinaryNode& Binary::memoiseBinary(const Metadata& lhs, const Metadata& rhs, NodePool& pool) {
    ASSERT(isBinary(type));

    auto& set = pool.binary_manager.memoised;
    if(auto it = set.find(BinaryNodeKey(type, lhs, rhs)); it != set.end())
        return **it;

    const BinaryNode& node = createBinary<type>(lhs, rhs, pool);
    set.emplace(&node);
    return node;
}

template<Type type>
const BinaryNode& Binary::memoiseBinaryNodeFromSamePoolNoCopy(
    const BinaryNode& node,
    NodePool& pool) {
    ASSERT(isBinary(type));
    ASSERT(node.metadata.type == type);
    ASSERT(pool.containsNode(node));

    return **pool.binary_manager.memoised.emplace(&node).first;
}

#include "ki_cas_constexpr_memoised_node_codegen_binary_instantiations.inc"

}  // namespace Node

}  // namespace KiCAS2
