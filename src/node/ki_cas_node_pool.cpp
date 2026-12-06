#include "ki_cas_node_pool.h"

#ifndef NDEBUG
#include "ki_cas_node_integers.h"
#include "ki_cas_node_rationals.h"
#include "ki_cas_node_template.h"
#include <array>
#include <cassert>
#endif

namespace KiCAS2 {

namespace Node {

NodePool::NodePool(size_t initial_buffer_size) NOEXCEPT_IN_RELEASE
    : mem(initial_buffer_size), nary_manager(scratch_space, num_nodes) {
    #ifndef NDEBUG
    static constexpr std::array<
        const Metadata*,
        #include "ki_cas_constexpr_memoised_node_codegen_cnt_static_memoised.inc"
    > statically_memoised_nodes = {
        #include "ki_cas_constexpr_memoised_node_codegen_static_memoised_nodes.inc"
    };

    index_to_node.insert(
        index_to_node.begin(),
        statically_memoised_nodes.cbegin(),
        statically_memoised_nodes.cend());
    #endif
}

#ifndef NDEBUG
void NodePool::registerNode(const Metadata& node) {
    assert(node.index == index_to_node.size());
    index_to_node.push_back(&node);
}

const Metadata& NodePool::getNode(size_t index) noexcept {
    return *index_to_node[index];
}

bool NodePool::containsNode(const Metadata& node) noexcept {
    return (node.index < index_to_node.size()) && (&getNode(node.index) == &node);
}
#endif

}  // namespace Node

}  // namespace KiCAS2
