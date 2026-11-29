#include "ki_cas_node_unary_pool.h"

namespace KiCAS2 {

namespace Node {

UnaryNodeKey::UnaryNodeKey(Type type, const Metadata& child) NOEXCEPT_IN_RELEASE
    : type(type), child(child) {
    ASSERT(isUnary(type));
}

size_t UnaryHash::operator()(UnaryNodeKey a) const NOEXCEPT_IN_RELEASE {
    return std::hash<size_t>{}(a.child.index ^ a.type);
}

bool UnaryEquality::operator()(UnaryNodeKey a, UnaryNodeKey b) const NOEXCEPT_IN_RELEASE {
    return (a.type == b.type) && (&a.child == &b.child);
}

}  // namespace Node

}  // namespace KiCAS2
