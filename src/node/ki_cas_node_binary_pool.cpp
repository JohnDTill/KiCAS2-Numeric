#include "ki_cas_node_binary_pool.h"

namespace KiCAS2 {

namespace Node {

BinaryNodeKey::BinaryNodeKey(
    Type type, const Metadata& lhs, const Metadata& rhs) NOEXCEPT_IN_RELEASE
    : type(type), lhs(lhs), rhs(rhs) {
    ASSERT(isBinaryOrdered(type));
}

size_t BinaryHash::operator()(BinaryNodeKey a) const NOEXCEPT_IN_RELEASE {
    return std::hash<size_t>{}(a.lhs.index ^ a.type ^ (a.rhs.index << 12u));
}

bool BinaryEquality::operator()(BinaryNodeKey a, BinaryNodeKey b) const NOEXCEPT_IN_RELEASE {
    return (a.type == b.type) && (&a.lhs == &b.lhs) && (&a.rhs == &b.rhs);
}

}  // namespace Node

}  // namespace KiCAS2
