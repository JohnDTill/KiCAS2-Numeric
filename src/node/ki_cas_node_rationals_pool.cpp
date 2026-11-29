#include "ki_cas_node_rationals_pool.h"

namespace KiCAS2 {

namespace Node {

size_t mpqHash::operator()(const __mpq_struct* a) const NOEXCEPT_IN_RELEASE {
    ASSERT(std::abs(a->_mp_num._mp_size) * sizeof(mp_limb_t) > sizeof(uint64_t) ||
           std::abs(a->_mp_den._mp_size) * sizeof(mp_limb_t) > sizeof(uint64_t));
    return std::hash<size_t>{}(
        (a->_mp_num._mp_d[0] ^ a->_mp_num._mp_size) ^
        ((a->_mp_den._mp_d[0] ^ a->_mp_den._mp_size) << 12));
}

bool mpqEquality::operator()(const __mpq_struct* a, const __mpq_struct* b) const NOEXCEPT_IN_RELEASE {
    return mpq_equal(a, b);
}

}  // namespace Node

}  // namespace KiCAS2
