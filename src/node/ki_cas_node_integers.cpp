#include "ki_cas_node_integers.h"

#include "ki_cas_big_num_wrapper.h"
#include "ki_cas_node_pool.h"

#include <algorithm>
#include <bit>

namespace KiCAS2 {

namespace Node {

template<bool is_positive>
const NativeIntegerNode& Integer::createIntNoMemoise(uint64_t val, NodePool& pool) {
    // Do not bypass static memoisation range
    ASSERT(!(is_positive ? isStaticallyMemoisedPos(val) : isStaticallyMemoisedNeg(val)));

    void* ptr = pool.mem.allocate(sizeof(NativeIntegerNode));
    const Type type = is_positive ? TypeIntNativePos : TypeIntNativeNeg;
    const NativeIntegerNode& node = *new (ptr) NativeIntegerNode(pool.num_nodes++, val, type);
    REGISTER_NODE(pool, node);

    return node;
}
template const NativeIntegerNode& Integer::createIntNoMemoise<false>(uint64_t val, NodePool& pool);
template const NativeIntegerNode& Integer::createIntNoMemoise<true>(uint64_t val, NodePool& pool);

template<bool is_positive>
const NativeIntegerNode& Integer::createInt(uint64_t val, NodePool& pool) {
    const bool is_statically_memoised = is_positive
        ? isStaticallyMemoisedPos(val)
        : isStaticallyMemoisedNeg(val);
    if(is_statically_memoised) [[likely]]
        return getStaticMemoised<is_positive>(val);
    else
        return createIntNoMemoise<is_positive>(val, pool);
}
template const NativeIntegerNode& Integer::createInt<false>(uint64_t val, NodePool& pool);
template const NativeIntegerNode& Integer::createInt<true>(uint64_t val, NodePool& pool);

template<bool make_copy, bool owns_lifetime>
const BigIntegerNode& Integer::createInt(__mpz_struct val, NodePool& pool) {
    static_assert(owns_lifetime || !make_copy);  // Copy w/out tracking is invalid

    if(make_copy){
        __mpz_struct copy;
        mpz_init_set(&copy, &val);
        val = copy;
    }

    void* ptr = pool.mem.allocate(sizeof(BigIntegerNode));
    BigIntegerNode& node = *new (ptr) BigIntegerNode(pool.num_nodes++, val);
    REGISTER_NODE(pool, node);

    if(owns_lifetime) pool.int_manager.to_free.push_back(&node.payload);

    return node;
}
template const BigIntegerNode& Integer::createInt<false,false>(__mpz_struct val, NodePool& pool);
template const BigIntegerNode& Integer::createInt<false,true>(__mpz_struct val, NodePool& pool);
template const BigIntegerNode& Integer::createInt<true,true>(__mpz_struct val, NodePool& pool);

template<bool is_positive>
const NativeIntegerNode& Integer::memoiseInt(uint64_t val, NodePool& pool) {
    if(isStaticallyMemoised<is_positive>(val))  [[likely]]
        return getStaticMemoised<is_positive>(val);

    const auto& [it, inserted] = is_positive
        ? pool.int_manager.memoised_native_pos.insert({val, nullptr})
        : pool.int_manager.memoised_native_neg.insert({val, nullptr});

    if(inserted)  [[likely]]
        it->second = &createIntNoMemoise<is_positive>(val, pool);

    return *it->second;
}
template const NativeIntegerNode& Integer::memoiseInt<false>(uint64_t val, NodePool& pool);
template const NativeIntegerNode& Integer::memoiseInt<true>(uint64_t val, NodePool& pool);

template<bool make_copy, bool owns_lifetime>
const Metadata& Integer::memoiseInt(__mpz_struct val, NodePool& pool) {
    static_assert(owns_lifetime || !make_copy);  // Copy w/out tracking is invalid

    constexpr int WORDS_PER_64BITS = sizeof(uint64_t)/sizeof(mp_limb_t);
    const bool is_native_range =
        (val._mp_size <= WORDS_PER_64BITS && val._mp_size >= -WORDS_PER_64BITS);
    if(is_native_range) [[unlikely]] {
        const bool is_positive = (val._mp_size >= 0);

        const uint64_t v = mpz_get_u64(val);

        if(!make_copy && owns_lifetime){
            // Free value since we are the owner
            mpz_clear(&val);
        }

        return is_positive ? memoiseInt<true>(v, pool) : memoiseInt<false>(v, pool);
    }

    return memoiseIntNoReduce<make_copy, owns_lifetime>(val, pool);
}
template const Metadata& Integer::memoiseInt<false,true>(__mpz_struct val, NodePool& pool);
template const Metadata& Integer::memoiseInt<true,true>(__mpz_struct val, NodePool& pool);
template const Metadata& Integer::memoiseInt<false,false>(__mpz_struct val, NodePool& pool);

template<bool make_copy, bool owns_lifetime>
const Metadata& Integer::memoiseIntNoReduce(__mpz_struct val, NodePool& pool) {
    static_assert(owns_lifetime || !make_copy);  // Copy w/out tracking is invalid

    constexpr int WORDS_PER_64BITS = sizeof(uint64_t)/sizeof(mp_limb_t);
    ASSERT(std::abs(val._mp_size) > WORDS_PER_64BITS);

    const auto& [it, inserted] = pool.int_manager.memoised_big.insert({&val, nullptr});
    if(inserted) [[likely]] {
        it->second = &createInt<make_copy, owns_lifetime>(val, pool);

        // we didn't want to copy the big int if it was already memoised,
        // but now the old key is borrowed and liable to be freed
        if(make_copy) it->first = &it->second->payload;
    }else if(!make_copy && owns_lifetime){
        // Free value since we are the owner
        mpz_clear(&val);
    }
    return *it->second;
}
template const Metadata& Integer::memoiseIntNoReduce<false,true>(__mpz_struct val, NodePool& pool);
template const Metadata& Integer::memoiseIntNoReduce<true,true>(__mpz_struct val, NodePool& pool);
template const Metadata& Integer::memoiseIntNoReduce<false,false>(__mpz_struct val, NodePool& pool);

template<bool is_positive>
const NativeIntegerNode& Integer::memoiseIntNodeWithCopy(const NativeIntegerNode& node, NodePool& pool) {
    ASSERT(node.metadata.type == (is_positive ? TypeIntNativePos : TypeIntNativeNeg)
           || (node.metadata.type == TypeZero));
    return memoiseInt<is_positive>(node.payload, pool);
}
template const NativeIntegerNode& Integer::memoiseIntNodeWithCopy<false>(const NativeIntegerNode& node, NodePool& pool);
template const NativeIntegerNode& Integer::memoiseIntNodeWithCopy<true>(const NativeIntegerNode& node, NodePool& pool);

template<bool is_positive>
const NativeIntegerNode& Integer::memoiseIntNodeFromSamePoolWithOwnership(const NativeIntegerNode& node, NodePool& pool) {
    ASSERT(pool.containsNode(node));
    ASSERT(node.metadata.type == (is_positive ? TypeIntNativePos : TypeIntNativeNeg)
           || (node.metadata.type == TypeZero));
    if(isStaticallyMemoised<is_positive>(node.payload)) [[likely]]
        return node;

    const auto& [it, inserted] = is_positive
        ? pool.int_manager.memoised_native_pos.insert({node.payload, &node})
        : pool.int_manager.memoised_native_neg.insert({node.payload, &node});

    return *it->second;
}
template const NativeIntegerNode& Integer::memoiseIntNodeFromSamePoolWithOwnership<false>(const NativeIntegerNode& node, NodePool& pool);
template const NativeIntegerNode& Integer::memoiseIntNodeFromSamePoolWithOwnership<true>(const NativeIntegerNode& node, NodePool& pool);

template<bool make_copy>
const Metadata& Integer::memoiseIntNode(const BigIntegerNode& node, NodePool& pool) {
    constexpr int WORDS_PER_64BITS = sizeof(uint64_t)/sizeof(mp_limb_t);
    const bool is_native_range =
        (node.payload._mp_size <= WORDS_PER_64BITS
         && node.payload._mp_size >= -WORDS_PER_64BITS);
    if(is_native_range) [[unlikely]] {
        const bool is_positive = (node.payload._mp_size >= 0);
        uint64_t v;

        if(sizeof(mp_limb_t) == sizeof(uint64_t))
            v = node.payload._mp_d[0];
        else if(std::endian::native == std::endian::little)
            v = reinterpret_cast<const uint64_t*>(node.payload._mp_d)[0];
        else
            v = node.payload._mp_d[1] | (static_cast<uint64_t>(node.payload._mp_d[0]) << 32);

        if(!make_copy){
            // Free value since we are the owner
            __mpz_struct deletable = node.payload;
            mpz_clear(&deletable);
        }

        return is_positive ? memoiseInt<true>(v, pool) : memoiseInt<false>(v, pool);
    }

    return memoiseIntNodeNoReduce<make_copy>(node, pool);
}

template<bool make_copy>
const Metadata& Integer::memoiseIntNodeNoReduce(const BigIntegerNode& node, NodePool& pool) {
    constexpr int WORDS_PER_64BITS = sizeof(uint64_t)/sizeof(mp_limb_t);
    ASSERT(std::abs(node.payload._mp_size) > WORDS_PER_64BITS);

    const auto& [it, inserted] = pool.int_manager.memoised_big.insert({&node.payload, &node});
    if(inserted) [[likely]] {
        if(make_copy){
            it->second = &createInt<make_copy>(node.payload, pool);

            // we didn't want to copy the big int if it was already memoised,
            // but now the old key is borrowed and liable to be freed
            it->first = &it->second->payload;
        }
    }else if(!make_copy){
        // Free value since we are the owner
        __mpz_struct deletable = node.payload;
        mpz_clear(&deletable);
    }
    return *it->second;
}

const Metadata& Integer::memoiseIntNodeWithCopy(const BigIntegerNode& node, NodePool& pool) {
    return memoiseIntNode<true>(node, pool);
}

const Metadata& Integer::memoiseIntNodeFromSamePoolWithOwnership(const BigIntegerNode& node, NodePool& pool) {
    ASSERT(pool.containsNode(node));
    return memoiseIntNode<false>(node, pool);
}

}  // namespace Node

}  // namespace KiCAS2
