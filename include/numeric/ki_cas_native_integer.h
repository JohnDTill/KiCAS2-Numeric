#ifndef KI_CAS_NATIVE_INTEGER_H
#define KI_CAS_NATIVE_INTEGER_H

#include <stdint.h>
#include <stddef.h>
#include <string>

namespace KiCAS2 {

/// Returns true if the calculation overflows
bool ckd_add(uint64_t* result, uint64_t a, uint64_t b) noexcept;

/// Returns true if the calculation overflows
bool ckd_mul(uint64_t* result, uint64_t a, uint64_t b) noexcept;

/// Incudes debug assertion that the calculation does not overflow
uint64_t knownfit_mul(uint64_t a, uint64_t b) noexcept;

/// Incudes debug assertion that the calculation does not underflow
uint64_t knownfit_sub(uint64_t a, uint64_t b) noexcept;

/// Returns true if no pure integer root exists
bool ckd_sqrt(uint64_t* result, uint64_t arg) noexcept;

/// Returns true if no pure integer root exists
bool ckd_cbrt(uint64_t* result, uint64_t arg) noexcept;

/// Returns true if no pure integer root exists
bool ckd_nrt(uint64_t* result, uint64_t arg, uint64_t power) noexcept;

/// Returns true if the calculation overflows
bool ckd_pow(uint64_t* result, uint64_t base, uint64_t power) noexcept;

/// Incudes debug assertion that the calculation does not overflow
uint64_t knownfit_pow(uint64_t base, uint64_t power) noexcept;

/// Append an integer to the end of the string
void write_native_int(std::string& str, uint64_t val);

/// Set an integer from a string of the form `['0' - '9']+`. Returns true if the value is too large to fit.
bool ckd_str2int(uint64_t* result, std::string_view str) noexcept;

/// Set an integer from a string of the form `['0' - '9']+`.
/// Incudes debug assertion that the conversion does not overflow.
uint64_t knownfit_str2int(std::string_view str) noexcept;

#if (!defined(__x86_64__) && !defined(__aarch64__) && !defined(_WIN64)) || !defined(_MSC_VER)

#if !defined(__x86_64__) && !defined(__aarch64__) && !defined(_WIN64)
typedef uint64_t WideType;
#else
typedef __uint128_t WideType;
#endif

struct DoubleInt {
    #if __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
    uint64_t low;
    uint64_t high;
    #else
    uint64_t high;
    uint64_t low;
    #endif
};

/// Set an integer from a string of the form `['0' - '9']+`.
/// Incudes debug assertion that the conversion does not overflow.
DoubleInt knownfit_str2wideint(std::string_view str) noexcept;
#endif

}  // namespace KiCAS2

#endif // KI_CAS_NATIVE_INTEGER_H
