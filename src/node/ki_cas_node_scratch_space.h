#ifndef KI_CAS_NODE_SCRATCH_SPACE_H
#define KI_CAS_NODE_SCRATCH_SPACE_H

#include <cstdint>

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
