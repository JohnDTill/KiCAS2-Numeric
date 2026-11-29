#ifndef KI_CAS_BOOLEAN_ALGEBRA_H
#define KI_CAS_BOOLEAN_ALGEBRA_H

#include "ki_cas_node_stack.h"
#include "ki_cas_node_template.h"

namespace KiCAS2 {

namespace Node {

const Metadata& logicalNot(const Metadata& arg, NodePool& pool);
const Metadata& logicalAnd(NodeStack& stack, NodePool& pool);
const Metadata& logicalOr(NodeStack& stack, NodePool& pool);

}  // namespace Node

}  // namespace KiCAS2

#endif  // #ifndef KI_CAS_BOOLEAN_ALGEBRA_H
