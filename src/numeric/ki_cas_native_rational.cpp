#include "ki_cas_native_rational.h"

#include "ki_cas_native_integer.h"
#include <bit>
#include <cassert>
#include <cstdint>
#include <limits>
#include <numeric>
#include <utility>

#if defined(_MSC_VER) && defined(_M_X64)
#include <intrin.h>
#endif

namespace KiCAS2 {

static inline std::pair<uint64_t, uint64_t> mul64x64(uint64_t a, uint64_t b) noexcept {
#if defined(__SIZEOF_INT128__)
    const __uint128_t prod = static_cast<__uint128_t>(a) * b;
    return {static_cast<uint64_t>(prod >> 64), static_cast<uint64_t>(prod)};
#elif defined(_MSC_VER) && defined(_M_X64)
    uint64_t hi;
    const uint64_t lo = _umul128(a, b, &hi);
    return {hi, lo};
#else
    const uint64_t a_lo = static_cast<uint32_t>(a);
    const uint64_t a_hi = a >> 32;
    const uint64_t b_lo = static_cast<uint32_t>(b);
    const uint64_t b_hi = b >> 32;

    const uint64_t p0 = a_lo * b_lo;
    const uint64_t p1 = a_lo * b_hi;
    const uint64_t p2 = a_hi * b_lo;
    const uint64_t p3 = a_hi * b_hi;

    const uint64_t mid = (p0 >> 32) + static_cast<uint32_t>(p1) + static_cast<uint32_t>(p2);
    const uint64_t hi = p3 + (p1 >> 32) + (p2 >> 32) + (mid >> 32);
    const uint64_t lo = (p0 & 0xffffffffull) | (mid << 32);
    return {hi, lo};
#endif
}

NativeRational::operator long double() const noexcept {
    return static_cast<long double>(num) / static_cast<long double>(den);
}

NativeRational::operator double() const noexcept {
    return static_cast<double>(num) / static_cast<double>(den);
}

NativeRational::operator float() const noexcept {
    return static_cast<float>(num) / static_cast<float>(den);
}

NativeRational::operator uint64_t() const noexcept {
    return num / den;
}

bool operator==(NativeRational a, uint64_t b) noexcept {
    // n/d = b  ⇒  n = d*b
    // d*b overflow  ⇒  n ≠ d*b  (because n fits in uint64_t)

    uint64_t b_times_a_den;
    return (ckd_mul(&b_times_a_den, a.den, b) == false) && (a.num == b_times_a_den);
}

bool operator!=(NativeRational a, uint64_t b) noexcept {
    uint64_t b_times_a_den;
    return ckd_mul(&b_times_a_den, a.den, b) || (a.num != b_times_a_den);
}

bool operator==(uint64_t a, NativeRational b) noexcept {
    return b == a;
}

bool operator!=(uint64_t a, NativeRational b) noexcept {
    return b != a;
}

bool operator>(NativeRational a, uint64_t b) noexcept {
    // n/d > b  ⇒  n > d*b
    // d*b overflow  ⇒  n < d*b  (because n fits in uint64_t)

    uint64_t b_times_a_den;
    return (ckd_mul(&b_times_a_den, a.den, b) == false) && (a.num > b_times_a_den);
}

bool operator>=(NativeRational a, uint64_t b) noexcept {
    uint64_t b_times_a_den;
    return (ckd_mul(&b_times_a_den, a.den, b) == false) && (a.num >= b_times_a_den);
}

bool operator<(NativeRational a, uint64_t b) noexcept {
    uint64_t b_times_a_den;
    return ckd_mul(&b_times_a_den, a.den, b) || (a.num < b_times_a_den);
}

bool operator<=(NativeRational a, uint64_t b) noexcept {
    uint64_t b_times_a_den;
    return ckd_mul(&b_times_a_den, a.den, b) || (a.num <= b_times_a_den);
}

bool operator>(uint64_t a, NativeRational b) noexcept {
    return b < a;
}

bool operator>=(uint64_t a, NativeRational b) noexcept {
    return b <= a;
}

bool operator<(uint64_t a, NativeRational b) noexcept {
    return b > a;
}

bool operator<=(uint64_t a, NativeRational b) noexcept {
    return b >= a;
}

bool operator==(NativeRational a, NativeRational b) noexcept {
    // a/b == c/d  ⇒  a*d == c*b
    return mul64x64(a.num, b.den) == mul64x64(b.num, a.den);
}

bool operator!=(NativeRational a, NativeRational b) noexcept {
    return !(a == b);
}

bool operator>(NativeRational a, NativeRational b) noexcept {
    // a/b > c/d  ⇒  a*d > c*b
    return mul64x64(a.num, b.den) > mul64x64(b.num, a.den);
}

bool operator>=(NativeRational a, NativeRational b) noexcept {
    // a/b ≥ c/d  ⇒  a*d ≥ c*b
    return mul64x64(a.num, b.den) >= mul64x64(b.num, a.den);
}

bool operator<(NativeRational a, NativeRational b) noexcept {
    return b > a;
}

bool operator<=(NativeRational a, NativeRational b) noexcept {
    return b >= a;
}

void NativeRational::reduceInPlace() noexcept {
    assert(den != 0);
    const uint64_t gcd = std::gcd(num, den);
    assert(gcd != 0);
    if(gcd != 1){
        num /= gcd;
        den /= gcd;
    }
}

NativeRational NativeRational::reciprocal() const noexcept {
    assert(num != 0);
    return NativeRational(den, num);
}

template<bool typeset_fraction>
void write_native_rational(std::string& str, NativeRational val) {
    if constexpr (typeset_fraction) str += "⁜frac⏴";
    write_native_int(str, val.num);
    if constexpr (typeset_fraction) str += "⏵⏴";
    else str += '/';
    write_native_int(str, val.den);
    if constexpr (typeset_fraction) str += "⏵";
}
template void write_native_rational<false>(std::string&, NativeRational);
template void write_native_rational<true>(std::string&, NativeRational);

constexpr uint64_t powers_of_ten[] = {
    1,
    10,
    100,
    1000,
    10000,
    100000,
    1000000,
    10000000,
    100000000,
    1000000000uLL,
    10000000000uLL,
    100000000000uLL,
    1000000000000uLL,
    10000000000000uLL,
    100000000000000uLL,
    1000000000000000uLL,
    10000000000000000uLL,
    100000000000000000uLL,
    1000000000000000000uLL,
    10000000000000000000uLL,
};

// Check this rather than specify it to make sure the macro worked
static_assert(sizeof(powers_of_ten)/sizeof(uint64_t) == std::numeric_limits<uint64_t>::digits10+1);

constexpr uint64_t powers_of_five[] = {
    1,
    5,
    25,
    125,
    625,
    3125,
    15625,
    78125,
    390625,
    1953125,
    9765625uLL,
    48828125uLL,
    244140625uLL,
    1220703125uLL,
    6103515625uLL,
    30517578125uLL,
    152587890625uLL,
    762939453125uLL,
    3814697265625uLL,
    19073486328125uLL,
    95367431640625uLL,
    476837158203125uLL,
    2384185791015625uLL,
    11920928955078125uLL,
    59604644775390625uLL,
    298023223876953125uLL,
    1490116119384765625uLL,
    7450580596923828125uLL,
};
constexpr size_t MAX_NATIVE_POWERS_OF_FIVE = sizeof(powers_of_five)/sizeof(uint64_t) - 1;

bool write_native_rational_in_decimal_fmt(std::string& str, NativeRational val){
    uint64_t den = val.den;
    if(den == 1) return false;

    const uint8_t num_2_factors = std::countr_zero(den);
    den >>= num_2_factors;

    uint8_t num_5_factors = 0;
    while(den % 5 == 0){
        den /= 5;
        num_5_factors++;
    }

    if(den != 1) return false;

    uint64_t scaling;
    uint64_t num_decimal_places;
    if(num_5_factors >= num_2_factors){
        scaling = (1uLL << (num_5_factors - num_2_factors));
        num_decimal_places = num_5_factors;
    }else{
        const size_t five_exponent = num_2_factors - num_5_factors;
        if(five_exponent > MAX_NATIVE_POWERS_OF_FIVE) return false;  // Technically writeable, but don't bother with big num expansion
        scaling = powers_of_five[five_exponent];
        num_decimal_places = num_2_factors;
    }

    uint64_t scaled_num;
    const uint64_t sze_before_num = str.size();
    if(ckd_mul(&scaled_num, val.num, scaling)) return false;  // Technically writeable, but don't bother with big num expansion
    write_native_int(str, scaled_num);
    const uint64_t digits_num = str.size() - sze_before_num;

    if(digits_num <= num_decimal_places){
        const size_t pad = static_cast<size_t>(num_decimal_places - digits_num);
        str.insert(static_cast<size_t>(sze_before_num), 2 + pad, '0');
        str[static_cast<size_t>(sze_before_num) + 1] = '.';
    }else{
        str.insert(str.end()-num_decimal_places, '.');
    }

    return true;
}

bool ckd_strdecimaltail2rat(NativeRational* result, std::string_view str) noexcept {
    assert(str.at(0) == '.');
    #ifndef NDEBUG
    for(uint64_t i = 1; i < str.size(); i++) assert(str[i] >= '0' && str[i] <= '9');
    #endif

    // Omit trailing zeros
    uint64_t back_index = str.size()-1;
    while(str[back_index] == '0') back_index--;
    if(back_index == 0){
        // Only trailing zeros
        result->num = 0;
        result->den = 1;
        return false;
    }
    const std::string_view digits = str.substr(1, back_index);

    // The denominator has factors (2 * 5)^len(digits)
    // Because we have eliminated all factors of 10 from the numerator,
    // the common factors are, mutually exclusively:
    //   Instances of 2
    //   Instances of 5

    if(digits.back() == '5'){
        // Give up if the numerator does not fit.
        // There are pathological cases where the numerator does not fit but the result would,
        // but we simply report overflow.
        uint64_t num;
        if(digits.size() >= 64 || ckd_str2int(&num, digits)) return true;
        num /= 5;

        uint8_t cnt_den_5_factors = static_cast<uint8_t>(digits.size() - 1);
        const uint8_t cnt_den_2_factors = static_cast<uint8_t>(digits.size());

        uint64_t num_div_5 = num / 5;
        uint64_t num_mod_5 = num % 5;
        while(num_mod_5 == 0){
            num = num_div_5;
            assert(cnt_den_5_factors > 0);
            cnt_den_5_factors--;
            if(cnt_den_5_factors == 0) break;

            num_div_5 = num / 5;
            num_mod_5 = num % 5;
        }
        if (cnt_den_5_factors > MAX_NATIVE_POWERS_OF_FIVE) return true;

        result->num = num;
        const uint64_t den_2_factors = (1uLL << cnt_den_2_factors);
        const uint64_t den_5_factors = powers_of_five[cnt_den_5_factors];

        if(sizeof(uint64_t) == 4){
            // If the numerator fits, the denominator necessarily fits on 32-bit systems
            //                (2^32 - 1) = 4294967295
            // The largest denominator is 10000000000 = 10 ^ ⌈log₁₀(2^32 - 1)⌉
            // and (10 ^ ⌈log₁₀(2^32 - 1)⌉ / 5) < 2^32 - 1

            result->den = knownfit_mul(den_2_factors, den_5_factors);
            return false;
        }else{
            // One division by 5 is not sufficient to guarantee the denominator fits on 64-bit systems
            //                (2^64 - 1) = 18446744073709551615
            // The largest denominator is 100000000000000000000
            // Clearly                     20000000000000000000
            //                           > 18446744073709551615

            return ckd_mul(&result->den, den_2_factors, den_5_factors);
        }
    }else{
        // Give up if the numerator does not fit.
        // There are pathological cases where the numerator does not fit but the result would,
        // but we simply report overflow.
        uint64_t num;
        if(digits.size() > MAX_NATIVE_POWERS_OF_FIVE || ckd_str2int(&num, digits)) return true;

        const uint8_t cnt_num_2_factors_removed =
            std::min<uint8_t>(static_cast<uint8_t>(std::countr_zero(num)), static_cast<uint8_t>(digits.size()));
        num >>= cnt_num_2_factors_removed;

        const uint8_t cnt_den_5_factors = static_cast<uint8_t>(digits.size());
        const uint8_t cnt_den_2_factors = cnt_den_5_factors - cnt_num_2_factors_removed;

        result->num = num;
        const uint64_t den_2_factors = (1uLL << cnt_den_2_factors);
        const uint64_t den_5_factors = powers_of_five[cnt_den_5_factors];

        return ckd_mul(&result->den, den_2_factors, den_5_factors);
    }
}

bool ckd_strdecimal2rat(NativeRational* result, std::string_view str) noexcept {
    assert(!str.empty());
    return ckd_strdecimal2rat(result, str, str.find('.'));
}

bool ckd_strdecimal2rat(NativeRational* result, std::string_view str, uint64_t decimal_index) noexcept {
    assert(str.at(decimal_index) == '.');
    assert(str.length() >= 2);
    #ifndef NDEBUG
    for(uint64_t i = 0; i < str.size(); i++) assert((str[i] >= '0' && str[i] <= '9') || (i == decimal_index));
    #endif

    if(decimal_index == 0) return ckd_strdecimaltail2rat(result, str);

    uint64_t leading;
    return ckd_strdecimaltail2rat(result, str.substr(decimal_index))
           || ckd_str2int(&leading, str.substr(0, decimal_index))
           || ckd_mul(&leading, leading, result->den)
           || ckd_add(&result->num, leading, result->num);
}

static inline void copy(char* dest, std::string_view str) noexcept {
    for(const char ch : str) *dest++ = ch;
}

bool ckd_strdecimal2rat_times10toPos(NativeRational* result, std::string_view str, uint64_t power) noexcept {
    const uint64_t decimal_index = str.find('.');
    if(decimal_index == std::string::npos){
        result->den = 1;
        return power >= (sizeof(powers_of_ten) / sizeof(uint64_t))
               || ckd_str2int(&result->num, str)
               || ckd_mul(&result->num, result->num, powers_of_ten[power]);
    }

    uint64_t leading_start = 0;
    while(str[leading_start] == '0') leading_start++;
    leading_start = std::min(leading_start, decimal_index-1);
    uint64_t trailing_end = str.size()-1;
    while(str[trailing_end] == '0') trailing_end--;

    const uint64_t num_leading_digits = decimal_index - leading_start;
    const std::string_view leading_digits = str.substr(leading_start, num_leading_digits);
    const uint64_t num_trailing_digits = trailing_end-decimal_index;
    const std::string_view trailing_digits = str.substr(decimal_index+1, num_trailing_digits);

    // Effectively shift the decimal to the right by power places
    char buffer[std::numeric_limits<uint64_t>::digits10+1];
    if(power >= num_trailing_digits){
        const uint64_t num_digits = num_leading_digits + num_trailing_digits;
        if(num_digits > std::numeric_limits<uint64_t>::digits10) return true;
        copy(buffer, leading_digits);
        copy(buffer+num_leading_digits, trailing_digits);

        power -= num_trailing_digits;
        result->den = 1;
        return power >= (sizeof(powers_of_ten) / sizeof(uint64_t))
               || ckd_str2int(&result->num, std::string_view(buffer, num_digits))
               || ckd_mul(&result->num, result->num, powers_of_ten[power]);
    }else{
        const uint64_t num_leading_digits_after_shift = num_leading_digits + power;
        const uint64_t num_trailing_digits_after_shift = num_trailing_digits - power;
        if(num_leading_digits_after_shift > std::numeric_limits<uint64_t>::digits10) return true;
        copy(buffer, leading_digits);
        copy(buffer+num_leading_digits, trailing_digits.substr(0, power));

        uint64_t leading;
        if(ckd_str2int(&leading, std::string_view(buffer, num_leading_digits_after_shift))) return true;

        if(num_trailing_digits_after_shift > std::numeric_limits<uint64_t>::digits10) return true;
        buffer[0] = '.';
        copy(buffer+1, trailing_digits.substr(power));

        return ckd_strdecimaltail2rat(result, std::string_view(buffer, 1+num_trailing_digits_after_shift))
               || ckd_mul(&leading, leading, result->den)
               || ckd_add(&result->num, leading, result->num);
    }
}

static bool ckd_strinteger2rat_times10toNeg(NativeRational* result, std::string_view str, uint64_t power) noexcept {
    uint64_t leading_start = 0;
    while(leading_start < str.size() && str[leading_start] == '0') leading_start++;

    if(leading_start == str.size()){
        result->num = 0;
        result->den = 1;
        return false;
    }

    const uint64_t num_digits = str.size() - leading_start;
    if(num_digits==0){
        result->num = 0;
        result->den = 1;
        return false;
    }
    const std::string_view digits = str.substr(leading_start, num_digits);

    // Effectively shift the decimal to the left by power places
    char buffer[std::numeric_limits<uint64_t>::digits10+1];
    if(num_digits <= power){
        if(num_digits > std::numeric_limits<uint64_t>::digits10) return true;
        buffer[0] = '.';
        copy(buffer+1, digits);

        power -= num_digits;
        result->den = 1;

        return power >= (sizeof(powers_of_ten) / sizeof(uint64_t))
               || ckd_strdecimaltail2rat(result, std::string_view(buffer, num_digits+1))
               || ckd_mul(&result->den, result->den, powers_of_ten[power]);
    }else{
        const uint64_t num_leading_digits_after_shift = num_digits - power;
        const uint64_t num_trailing_digits_after_shift = power;
        if(num_leading_digits_after_shift > std::numeric_limits<uint64_t>::digits10) return true;
        copy(buffer, digits.substr(0, num_leading_digits_after_shift));

        uint64_t leading;
        if(ckd_str2int(&leading, std::string_view(buffer, num_leading_digits_after_shift))) return true;

        if(num_trailing_digits_after_shift > std::numeric_limits<uint64_t>::digits10) return true;
        buffer[0] = '.';
        copy(buffer+1, digits.substr(num_leading_digits_after_shift));

        return ckd_strdecimaltail2rat(result, std::string_view(buffer, 1+num_trailing_digits_after_shift))
               || ckd_mul(&leading, leading, result->den)
               || ckd_add(&result->num, leading, result->num);
    }
}

bool ckd_strdecimal2rat_times10toNeg(NativeRational* result, std::string_view str, uint64_t power) noexcept {
    const uint64_t decimal_index = str.find('.');
    if(decimal_index == std::string::npos) return ckd_strinteger2rat_times10toNeg(result, str, power);

    uint64_t leading_start = 0;
    while(str[leading_start] == '0') leading_start++;
    uint64_t trailing_end = str.size()-1;
    while(str[trailing_end] == '0') trailing_end--;

    const uint64_t num_leading_digits = decimal_index - leading_start;
    const std::string_view leading_digits = str.substr(leading_start, num_leading_digits);
    const uint64_t num_trailing_digits = trailing_end-decimal_index;
    const std::string_view trailing_digits = str.substr(decimal_index+1, num_trailing_digits);
    const uint64_t num_digits = num_leading_digits + num_trailing_digits;
    if(num_digits==0){
        result->num = 0;
        result->den = 1;
        return false;
    }

    // Effectively shift the decimal to the left by power places
    char buffer[std::numeric_limits<uint64_t>::digits10+1];
    if(num_leading_digits <= power){
        if(num_digits > std::numeric_limits<uint64_t>::digits10) return true;
        buffer[0] = '.';
        copy(buffer+1, leading_digits);
        copy(buffer+1+num_leading_digits, trailing_digits);

        power -= num_leading_digits;
        result->den = 1;

        return power >= (sizeof(powers_of_ten) / sizeof(uint64_t))
               || ckd_strdecimaltail2rat(result, std::string_view(buffer, num_digits+1))
               || ckd_mul(&result->den, result->den, powers_of_ten[power]);
    }else{
        const uint64_t num_leading_digits_after_shift = num_leading_digits - power;
        const uint64_t num_trailing_digits_after_shift = num_trailing_digits + power;
        if(num_leading_digits_after_shift > std::numeric_limits<uint64_t>::digits10) return true;
        copy(buffer, leading_digits.substr(0, num_leading_digits_after_shift));

        uint64_t leading;
        if(ckd_str2int(&leading, std::string_view(buffer, num_leading_digits_after_shift))) return true;

        if(num_trailing_digits_after_shift > std::numeric_limits<uint64_t>::digits10) return true;
        buffer[0] = '.';
        copy(buffer+1, leading_digits.substr(num_leading_digits_after_shift));
        copy(buffer+1+power, trailing_digits);

        return ckd_strdecimaltail2rat(result, std::string_view(buffer, 1+num_trailing_digits_after_shift))
               || ckd_mul(&leading, leading, result->den)
               || ckd_add(&result->num, leading, result->num);
    }
}

bool ckd_strscientific2rat(NativeRational* result, std::string_view str) noexcept {
    const uint64_t e_index = str.find('e');
    assert(e_index != std::string::npos);
    const uint64_t e_start = e_index+1;
    uint64_t exp;
    if(str[e_start] == '-'){
        return ckd_str2int(&exp, str.substr(e_start+1))
               || ckd_strdecimal2rat_times10toNeg(result, str.substr(0, e_index), exp);
    }else{
        return ckd_str2int(&exp, str.substr(e_start + (str[e_start]=='+')))
               || ckd_strdecimal2rat_times10toPos(result, str.substr(0, e_index), exp);
    }
}

}  // namespace KiCAS2
