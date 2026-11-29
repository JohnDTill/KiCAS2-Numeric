#ifndef KI_CAS_NATIVE_RATIONAL_H
#define KI_CAS_NATIVE_RATIONAL_H

#include "ki_cas_test_hooks.h"
#include "ki_cas_typesetting_flags.h"
#include <cinttypes>
#include <stddef.h>
#include <string>

namespace KiCAS2 {

struct NativeRational {
    uint64_t num;
    uint64_t den;

    constexpr NativeRational() noexcept = default;

    constexpr NativeRational(uint64_t numerator, uint64_t denominator) NOEXCEPT_IN_RELEASE
        : num(numerator), den(denominator) {
        ASSERT(denominator != 0);
    }

    operator long double() const noexcept;
    operator double() const noexcept;
    operator float() const noexcept;
    operator std::pair<uint64_t, uint64_t>() const noexcept { return {num, den}; }
    explicit operator uint64_t() const noexcept;

    friend bool operator==(NativeRational a, uint64_t b) noexcept;
    friend bool operator!=(NativeRational a, uint64_t b) noexcept;
    friend bool operator==(uint64_t a, NativeRational b) noexcept;
    friend bool operator!=(uint64_t a, NativeRational b) noexcept;
    friend bool operator>(NativeRational a, uint64_t b) noexcept;
    friend bool operator>=(NativeRational a, uint64_t b) noexcept;
    friend bool operator<(NativeRational a, uint64_t b) noexcept;
    friend bool operator<=(NativeRational a, uint64_t b) noexcept;
    friend bool operator>(uint64_t a, NativeRational b) noexcept;
    friend bool operator>=(uint64_t a, NativeRational b) noexcept;
    friend bool operator<(uint64_t a, NativeRational b) noexcept;
    friend bool operator<=(uint64_t a, NativeRational b) noexcept;

    friend bool operator==(NativeRational a, NativeRational b) noexcept;
    friend bool operator!=(NativeRational a, NativeRational b) noexcept;
    friend bool operator>(NativeRational a, NativeRational b) noexcept;
    friend bool operator>=(NativeRational a, NativeRational b) noexcept;
    friend bool operator<(NativeRational a, NativeRational b) noexcept;
    friend bool operator<=(NativeRational a, NativeRational b) noexcept;

    /// Canonicalise by eliminating common factors in numerator and denominator
    void reduceInPlace() noexcept;

    NativeRational reciprocal() const noexcept;
};

/// Returns true if the calculation overflows.
/// reduction is performed if required to fit, but the result is NOT canonicalised
bool ckd_mul(NativeRational* result, NativeRational a, uint64_t b) noexcept;

/// Returns true if the calculation overflows
/// reduction is performed if required to fit, but the result is NOT canonicalised
bool ckd_mul(NativeRational* result, NativeRational a, NativeRational b) noexcept;

/// Returns true if the calculation overflows.
/// reduction is performed if required to fit, but the result is NOT canonicalised
bool ckd_div(NativeRational* result, NativeRational a, uint64_t b) noexcept;

/// Returns true if the calculation overflows
/// reduction is performed if required to fit, but the result is NOT canonicalised
bool ckd_div(NativeRational* result, NativeRational a, NativeRational b) noexcept;

/// Returns true if the calculation overflows
/// reduction is performed if required to fit, but the result is NOT canonicalised
bool ckd_add(NativeRational* result, NativeRational a, uint64_t b) noexcept;

/// Returns true if the calculation overflows
/// reduction is performed if required to fit, but the result is NOT canonicalised
bool ckd_add(NativeRational* result, NativeRational a, NativeRational b) noexcept;

/// Requires a > b, asserts otherwise
/// This operation is fundamentally always possible without size considerations
NativeRational sub(NativeRational a, uint64_t b) noexcept;

/// Returns true if the calculation overflows
/// Requires a > b, asserts otherwise
/// reduction is performed if required to fit, but the result is NOT canonicalised
bool ckd_sub(NativeRational* result, uint64_t a, NativeRational b) noexcept;

/// Returns true if the calculation overflows
/// Requires a > b, asserts otherwise
/// reduction is performed if required to fit, but the result is NOT canonicalised
bool ckd_sub(NativeRational* result, NativeRational a, NativeRational b) noexcept;

/// Append a rational to the end of the string
template<bool typeset_fraction=false> void write_native_rational(std::string& str, NativeRational val);

/// Append a rational to the end of the string, handling the sign to write an addition term
template<bool typeset_fraction=false> void write_native_rational_term(std::string& str, NativeRational val);

/// Append a rational to the end of the string as a decimal
bool write_native_rational_in_decimal_fmt(std::string& str, NativeRational val);

/// Set a NativeRational from a string of the form `'.' ['0'-'9']*`.
/// The resulting NativeRational is fully reduced.
/// Returns true if the value is too large to fit.
bool ckd_strdecimaltail2rat(NativeRational* result, std::string_view str) noexcept;

/// Set a NativeRational from a string of the form `(['0'-'9']+ '.' ['0'-'9']*) | ['0'-'9']* '.' ['0'-'9']+`.
/// The resulting NativeRational is fully reduced.
/// Returns true if the value is too large to fit.
bool ckd_strdecimal2rat(NativeRational* result, std::string_view str) noexcept;

/// Set a NativeRational from a string of the form `(['0'-'9']+ '.' ['0'-'9']*) | ['0'-'9']* '.' ['0'-'9']+`.
/// The resulting NativeRational is fully reduced.
/// Returns true if the value is too large to fit.
bool ckd_strdecimal2rat(NativeRational* result, std::string_view str, uint64_t decimal_index) noexcept;

/// Set a NativeRational from a string of the form:
/// `['0'-'9']+ ('.' ['0'-'9']*)? 'e' ('+' | '-')? ['0'-'9']+`.
/// or `'.' ['0'-'9']+ 'e' ('+' | '-')? ['0'-'9']+`
/// The resulting NativeRational is fully reduced.
/// Returns true if the value is too large to fit.
bool ckd_strscientific2rat(NativeRational* result, std::string_view str) noexcept;

}  // namespace KiCAS2

#endif // KI_CAS_NATIVE_RATIONAL_H
