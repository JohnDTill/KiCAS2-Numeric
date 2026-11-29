#include "ki_cas_node_integers_pool.h"

namespace KiCAS2 {

namespace Node {

size_t mpzHash::operator()(const __mpz_struct* a) const NOEXCEPT_IN_RELEASE {
    ASSERT(std::abs(a->_mp_size) * sizeof(mp_limb_t) > sizeof(uint64_t));
    return std::hash<mp_limb_t>{}(a->_mp_d[0] ^ a->_mp_size);
}

bool mpzEquality::operator()(const __mpz_struct* a, const __mpz_struct* b) const NOEXCEPT_IN_RELEASE {
    ASSERT(std::abs(a->_mp_size) * sizeof(mp_limb_t) > sizeof(uint64_t));
    ASSERT(std::abs(b->_mp_size) * sizeof(mp_limb_t) > sizeof(uint64_t));
    return mpz_cmp(a, b) == 0;
}

NodePoolIntManager::~NodePoolIntManager() noexcept {
    for(__mpz_struct* big_int : to_free) mpz_clear(big_int);
}

}  // namespace Node

}  // namespace KiCAS2
