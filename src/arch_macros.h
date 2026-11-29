#ifndef ARCH_MACROS_H
#define ARCH_MACROS_H

#include <cstddef>
#include <cstdint>

namespace KiCAS2 {

#if defined(Word64)
    #if defined(Word32)
        #error "Defined both 64-bit and 32-bit"
    #endif
    static_assert(sizeof(size_t) == 8);
#elif defined(Word32)
    static_assert(sizeof(size_t) == 4);
#elif SIZE_MAX > 0xFFFFFFFFULL
    #define Word64
    static_assert(sizeof(size_t) == 8);
#else
    #define Word32
    static_assert(sizeof(size_t) == 4);
#endif

}  // namespace KiCAS2

#endif  // #ifndef ARCH_MACROS_H
