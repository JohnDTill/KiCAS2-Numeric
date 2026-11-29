#include "ki_cas_native_integer.h"

#include <cassert>
#include <charconv>
#include <cmath>
#include <flint/ulong_extras.h>

#if __cplusplus >= 202302L
#include <stdckdint.h>
#endif

namespace KiCAS2 {

bool ckd_add(uint64_t* result, uint64_t a, uint64_t b) noexcept {
#if __cplusplus >= 202302L
    return std::ckd_add(result, a, b);
#elif defined(__clang__)
    return __builtin_add_overflow(a, b, result);
#else
    *result = a + b;
    return *result < a;
#endif
}

bool ckd_mul(uint64_t* result, uint64_t a, uint64_t b) noexcept {
#if __cplusplus >= 202302L
    return std::ckd_mul(result, a, b);
#elif defined(__clang__)
    return __builtin_mul_overflow(a, b, result);
#else
    *result = a * b;
    return a != 0 && (*result) / a != b;
#endif
}

uint64_t knownfit_mul(uint64_t a, uint64_t b) noexcept {
    assert(a == 0 || (a * b) / a == b);
    return a * b;
}

uint64_t knownfit_sub(uint64_t a, uint64_t b) noexcept {
    assert(a >= b);
    return a - b;
}

bool ckd_sqrt(uint64_t* result, uint64_t arg) noexcept {
    // Adequate precision confirmed for 64-bit numbers, see tests
    *result = static_cast<uint64_t>(std::sqrt(static_cast<double>(arg)));
    return (*result) * (*result) != arg;
}

bool ckd_cbrt(uint64_t* result, uint64_t arg) noexcept {
    // Adequate precision confirmed for 64-bit numbers, see tests
    if constexpr (sizeof(ulong) >= sizeof(uint64_t)) {
        *result = n_cbrt(arg);
    } else {
        *result = static_cast<uint64_t>(std::cbrt(static_cast<double>(arg)) + 0.5);
    }
    return (*result) * (*result) * (*result) != arg;
}

bool ckd_nrt(uint64_t* result, uint64_t arg, uint64_t power) noexcept {
    assert(power >= 4);

    const auto fp_result = std::pow(arg, 1.0/static_cast<double>(power));
    *result = static_cast<uint64_t>(fp_result + 0.5);

    constexpr double tol = 1e-11;
    const auto error = fp_result - *result;
    if(error > tol || error < -tol) return true;

    // EVENTUALLY: it would be nice if we could rely on the tolerance only,
    //             but the search space to confirm no impure roots is enormous.
    return knownfit_pow(*result, power) != arg;
}

static uint64_t ckd_pow_helper(bool& overflowed, uint64_t base, uint64_t power) noexcept {
    if (power == 0) return 1;
    if (power == 1) return base;

    const uint64_t tmp = ckd_pow_helper(overflowed, base, power/2);
    if(overflowed) return 0;

    uint64_t result;
    if(power%2 == 0){
        overflowed = ckd_mul(&result, tmp, tmp);
    }else{
        overflowed = ckd_mul(&result, tmp, tmp);
        if(!overflowed) overflowed = ckd_mul(&result, base, result);
    }

    return result;
}

bool ckd_pow(uint64_t* result, uint64_t base, uint64_t power) noexcept {
    assert(base != 0 || power != 0);  // 0^0 is not generally defined
    bool overflowed = false;
    *result = ckd_pow_helper(overflowed, base, power);
    return overflowed;
}

uint64_t knownfit_pow(uint64_t base, uint64_t power) noexcept {
    #ifndef NDEBUG
    uint64_t result;
    const bool overflow = ckd_pow(&result, base, power);
    assert(overflow == false);
    return result;
    #else
    if constexpr (sizeof(ulong) >= sizeof(uint64_t)) {
        return n_pow(base, power);
    } else {
        uint64_t result = 1;
        while (power > 0) {
            if (power & 1) result *= base;
            power >>= 1;
            if (power > 0) base *= base;
        }
        return result;
    }
    #endif
}

void write_native_int(std::string& str, uint64_t val) {
    constexpr uint64_t max_digits = std::numeric_limits<uint64_t>::digits10 + 1;
    char buffer[max_digits];
    const std::to_chars_result result = std::to_chars(buffer, buffer + max_digits, val);
    assert(result.ec == std::errc());
    str.append(buffer, result.ptr - buffer);
}

bool ckd_str2int(uint64_t* result, std::string_view str) noexcept {
    assert(!str.empty());
    #ifndef NDEBUG
    for(const char ch : str) assert(ch >= '0' && ch <= '9');
    #endif

    const auto parse_result = std::from_chars(str.data(), str.data() + str.size(), *result);
    assert(parse_result.ec != std::errc::invalid_argument);
    assert(parse_result.ec == std::errc::result_out_of_range || parse_result.ptr == str.data()+str.size());

    return parse_result.ec == std::errc::result_out_of_range;
}

uint64_t knownfit_str2int(std::string_view str) noexcept {
    assert(!str.empty());
    #ifndef NDEBUG
    for(const char ch : str) assert(ch >= '0' && ch <= '9');
    #endif

    const char* iter = str.data();
    const char* end = iter + str.size();
    uint64_t ans = (*iter - '0');
    while(++iter != end) ans = ans * 10 + (*iter - '0');
    return ans;
}

#ifdef __SIZEOF_INT128__
DoubleInt knownfit_str2wideint(std::string_view str) noexcept {
    assert(!str.empty());
    #ifndef NDEBUG
    for(const char ch : str) assert(ch >= '0' && ch <= '9');
    #endif

    const char* iter = str.data();
    const char* end = iter + str.size();
    WideType ans = (*iter - '0');
    while(++iter != end) ans = ans * 10 + (*iter - '0');
    return DoubleInt{static_cast<uint64_t>(ans), static_cast<uint64_t>(ans >> 64)};
}
#endif

}  // namespace KiCAS2
