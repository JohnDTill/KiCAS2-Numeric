#include "ki_cas_node_integers_pool.h"

namespace KiCAS2 {

namespace Node {

NodePoolIntManager::~NodePoolIntManager() noexcept {
    for(__mpz_struct* big_int : to_free) mpz_clear(big_int);
}

}  // namespace Node

}  // namespace KiCAS2
