#include "ki_cas_node_rationals.h"

#include "ki_cas_big_num_wrapper.h"
#include "ki_cas_node_pool.h"

#include <bit>
#include <numeric>

namespace KiCAS2 {

namespace Node {

template<bool is_positive>
const NativeRationalNode& Rational::createRationalNoMemoise(NativeRational val, NodePool& pool) {
    ASSERT(!isStaticallyMemoised(val));
    ASSERT(val.den != 0);

    void* ptr = pool.mem.allocate(sizeof(NativeRationalNode));
    constexpr Type type = is_positive ? TypeRatNativePos : TypeRatNativeNeg;
    const NativeRationalNode& node = *new (ptr) NativeRationalNode(pool.num_nodes++, val, type);
    REGISTER_NODE(pool, node);

    return node;
}
template const NativeRationalNode& Rational::createRationalNoMemoise<true>(NativeRational val, NodePool& pool);
template const NativeRationalNode& Rational::createRationalNoMemoise<false>(NativeRational val, NodePool& pool);

template<bool is_positive>
const Metadata& Rational::createRational(NativeRational val, NodePool& pool) {
    if(isStaticallyMemoised(val)) [[likely]]
        return getStaticMemoised<is_positive>(val.num, val.den);
    else
        return createRationalNoMemoise<is_positive>(val, pool);
}
template const Metadata& Rational::createRational<true>(NativeRational val, NodePool& pool);
template const Metadata& Rational::createRational<false>(NativeRational val, NodePool& pool);

template<bool make_copy>
const BigRationalNode& Rational::createRat(__mpq_struct val, NodePool& pool) {
    ASSERT(mpz_cmp_ui(&val._mp_den, 0) != 0);

    if(make_copy){
        __mpq_struct copy = { 0 };
        mpq_set(&copy, &val);
        val = copy;
    }

    void* ptr = pool.mem.allocate(sizeof(BigRationalNode));
    BigRationalNode& node = *new (ptr) BigRationalNode(pool.num_nodes++, val);
    REGISTER_NODE(pool, node);

    pool.int_manager.to_free.push_back(&node.payload._mp_num);
    pool.int_manager.to_free.push_back(&node.payload._mp_den);

    return node;
}
template const BigRationalNode& Rational::createRat<true>(__mpq_struct val, NodePool& pool);
template const BigRationalNode& Rational::createRat<false>(__mpq_struct val, NodePool& pool);

template<bool is_positive, bool is_val_reduced>
const Metadata& Rational::memoiseRational(NativeRational val, NodePool& pool) {
    if(is_val_reduced){
        ASSERT(std::gcd(val.num, val.den) == 1);
        ASSERT(val.den >= 2);
    }

    if(isStaticallyMemoised(val)) [[likely]]
        return getStaticMemoised<is_positive>(val);

    if(!is_val_reduced){
        const auto gcd = std::gcd(val.num, val.den);
        if(gcd != 1) [[likely]] {
            val.num /= gcd;
            val.den /= gcd;
            if(isStaticallyMemoised(val)) [[likely]]
                return getStaticMemoised<is_positive>(val);
        }
    }

    if(!is_val_reduced && (val.den == 1))
        if(is_positive) return Integer::memoiseIntPositive(val.num, pool);
        else return Integer::memoiseIntNegative(val.num, pool);

    const auto& [it, inserted] = is_positive
        ? pool.rational_manager.memoised_native_pos.insert({val, nullptr})
        : pool.rational_manager.memoised_native_neg.insert({val, nullptr});

    if(inserted)  [[likely]]
        it->second = &createRationalNoMemoise<is_positive>(val, pool);

    return *it->second;
}
template const Metadata& Rational::memoiseRational<true,true>(NativeRational val, NodePool& pool);
template const Metadata& Rational::memoiseRational<false,true>(NativeRational val, NodePool& pool);
template const Metadata& Rational::memoiseRational<true,false>(NativeRational val, NodePool& pool);
template const Metadata& Rational::memoiseRational<false,false>(NativeRational val, NodePool& pool);

static constexpr size_t mp_limbs_in_u64 = sizeof(uint64_t) / sizeof(mp_limb_t);

template<bool make_copy>
const Metadata& Rational::memoiseRat(__mpq_struct val, NodePool& pool) {
    ASSERT(mpz_cmp_ui(&val._mp_den, 0) != 0);

    if(std::abs(val._mp_num._mp_size) <= mp_limbs_in_u64 &&
       val._mp_den._mp_size <= mp_limbs_in_u64){
        const NativeRational nat(mpz_get_u64(val._mp_num), mpz_get_u64(val._mp_den));
        const bool is_positive = (val._mp_num._mp_size >= 0);
        if(!make_copy) mpq_clear(&val);
        return is_positive
            ? memoiseRational<true, false>(nat, pool)
            : memoiseRational<false, false>(nat, pool);
    }

    if(val._mp_den._mp_size == 1 && val._mp_den._mp_d[0] == 1){
        if(make_copy){
            return Integer::memoiseIntWithCopy(val._mp_num, pool);
        }else{
            mpz_clear(&val._mp_den);
            return Integer::memoiseIntWithOwnership(val._mp_num, pool);
        }
    }

    mpq_canonicalize(&val);

    if(std::abs(val._mp_num._mp_size) <= mp_limbs_in_u64 &&
        val._mp_den._mp_size <= mp_limbs_in_u64){
        const NativeRational nat(mpz_get_u64(val._mp_num), mpz_get_u64(val._mp_den));
        if(!make_copy) mpq_clear(&val);
        return (val._mp_num._mp_size >= 0)
                   ? memoiseRational<true, false>(nat, pool)
                   : memoiseRational<false, false>(nat, pool);
    }

    if(val._mp_den._mp_size == 1 && val._mp_den._mp_d[0] == 1){
        if(make_copy){
            return Integer::memoiseIntWithCopy(val._mp_num, pool);
        }else{
            mpz_clear(&val._mp_den);
            return Integer::memoiseIntWithOwnership(val._mp_num, pool);
        }
    }

    return memoiseRatNoReduce<make_copy>(val, pool);
}
template const Metadata& Rational::memoiseRat<true>(__mpq_struct val, NodePool& pool);
template const Metadata& Rational::memoiseRat<false>(__mpq_struct val, NodePool& pool);

template<bool make_copy>
const BigRationalNode& Rational::memoiseRatNoReduce(__mpq_struct val, NodePool& pool) {
    #ifndef NDEBUG
    fmpz num = PTR_TO_COEFF(&val._mp_num);
    fmpz den = PTR_TO_COEFF(&val._mp_den);
    ASSERT(_fmpq_is_canonical(&num, &den));
    #endif
    ASSERT(std::abs(val._mp_num._mp_size) > mp_limbs_in_u64 ||
           std::abs(val._mp_den._mp_size) > mp_limbs_in_u64);
    ASSERT(std::abs(val._mp_den._mp_size) != 1 || val._mp_den._mp_d[0] != 1);

    const auto& [it, inserted] = pool.rational_manager.memoised.insert({&val, nullptr});
    if(inserted) [[likely]] {
        it->second = &createRat<make_copy>(val, pool);

        // we didn't want to copy the big rat if it was already memoised,
        // but now the old key is borrowed and liable to be freed
        if(make_copy) it->first = &it->second->payload;
    }else if(!make_copy){
        // Free value since we are the owner
        mpq_clear(&val);
    }
    return *it->second;
}
template const BigRationalNode& Rational::memoiseRatNoReduce<true>(__mpq_struct val, NodePool& pool);
template const BigRationalNode& Rational::memoiseRatNoReduce<false>(__mpq_struct val, NodePool& pool);

template<bool is_positive, bool is_val_reduced>
const Metadata& Rational::memoiseRatNodeFromSamePoolWithOwnership(const NativeRationalNode& node, NodePool& pool) {
    ASSERT(pool.containsNode(node));
    ASSERT(node.metadata.type == (is_positive ? TypeRatNativePos : TypeRatNativeNeg));
    ASSERT(std::gcd(node.payload.num, node.payload.den) == 1);
    ASSERT(node.payload.den >= 2);

    if(!is_val_reduced)
        return memoiseRatNodeWithCopy<is_positive, false>(node, pool);

    if(isStaticallyMemoised(node.payload)) [[likely]]
        return node;

    const auto& [it, inserted] = is_positive
         ? pool.rational_manager.memoised_native_pos.insert({node.payload, &node})
         : pool.rational_manager.memoised_native_neg.insert({node.payload, &node});

    return *it->second;
}
template const Metadata& Rational::memoiseRatNodeFromSamePoolWithOwnership<true, false>(const NativeRationalNode& node, NodePool& pool);
template const Metadata& Rational::memoiseRatNodeFromSamePoolWithOwnership<false, false>(const NativeRationalNode& node, NodePool& pool);
template const Metadata& Rational::memoiseRatNodeFromSamePoolWithOwnership<true, true>(const NativeRationalNode& node, NodePool& pool);
template const Metadata& Rational::memoiseRatNodeFromSamePoolWithOwnership<false, true>(const NativeRationalNode& node, NodePool& pool);

template<bool is_val_reduced>
const Metadata& Rational::memoiseRatNodeFromSamePoolWithOwnership(const BigRationalNode& node, NodePool& pool) {
    ASSERT(pool.containsNode(node));

    if(!is_val_reduced) return memoiseRatNodeWithCopy(node, pool);

    #ifndef NDEBUG
    fmpz num = PTR_TO_COEFF(mpq_numref(&node.payload));
    fmpz den = PTR_TO_COEFF(mpq_denref(&node.payload));
    ASSERT(_fmpq_is_canonical(&num, &den));
    ASSERT(std::abs(node.payload._mp_num._mp_size) > mp_limbs_in_u64 ||
           std::abs(node.payload._mp_den._mp_size) > mp_limbs_in_u64);
    ASSERT(std::abs(node.payload._mp_den._mp_size) != 1 ||
           node.payload._mp_den._mp_d[0] != 1);
    #endif

    const auto& it = pool.rational_manager.memoised.insert({&node.payload, &node}).first;

    return *it->second;
}
template const Metadata& Rational::memoiseRatNodeFromSamePoolWithOwnership<true>(const BigRationalNode& node, NodePool& pool);
template const Metadata& Rational::memoiseRatNodeFromSamePoolWithOwnership<false>(const BigRationalNode& node, NodePool& pool);

}  // namepsace Node

}  // namespace KiCAS2
