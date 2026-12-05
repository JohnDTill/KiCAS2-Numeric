#ifndef KI_CAS_NODE_SCRATCH_SPACE_H
#define KI_CAS_NODE_SCRATCH_SPACE_H

#include "ki_cas_node_integers_pool.h"
#include "ki_cas_node_rationals_pool.h"
#include "ki_cas_node_unary_pool.h"
#include "ki_cas_node_binary_pool.h"
#include "ki_cas_node_nary_pool.h"

#include <array>
#include <memory_resource>

#ifndef NDEBUG
#include <vector>
#endif

namespace KiCAS2 {

namespace Node {

/// A space to write on for each node.
struct NodeScratchSpace {
    bool is_visited;

#ifdef SUPPORT_NONUNIQUE_UNSORTED
    uint16_t count;
#endif
};

}  // namespace Node

}  // namespace KiCAS2

#endif  // #ifndef KI_CAS_NODE_SCRATCH_SPACE_H
