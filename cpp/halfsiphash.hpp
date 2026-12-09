// Copyright (c) 2026 Emilia Kozioł. All rights reserved.
// 
// HalfSipHash-2-4-32 implementation in C++20
// Used as a lightweight Message Authentication Code for SPI frames
//
// Algorithm designed by Jean-Philippe Aumasson and Daniel J. Bernstein (2012):
// "SipHash: a fast short-input PRF"
//
// Reference specification & test vectors:
// https://github.com/veorq/SipHash

#pragma once

#include <bit>
#include <cstdint>

#include "vector_halfsiphash.hpp"

namespace halfsiphash {

struct State {
    uint32_t v0;
    uint32_t v1;
    uint32_t v2;
    uint32_t v3;

    uint32_t k0;
    uint32_t k1;
};

[[gnu::always_inline]]
constexpr inline void reset(State& state) {
    state.v0 = state.k0;
    state.v1 = state.k1;
    state.v2 = 0x6c796765u ^ state.k0;
    state.v3 = 0x74656462u ^ state.k1;
}

[[gnu::always_inline]]
constexpr inline void init(State& state, uint32_t key0, uint32_t key1) {
    state.k0 = key0;
    state.k1 = key1;
    reset(state);
}

constexpr inline void sipround(State& state) {
    state.v0 += state.v1;
    state.v1 = std::rotl(state.v1, 5);
    state.v1 ^= state.v0;
    state.v0 = std::rotl(state.v0, 16);
    state.v2 += state.v3;
    state.v3 = std::rotl(state.v3, 8);
    state.v3 ^= state.v2;
    state.v0 += state.v3;
    state.v3 = std::rotl(state.v3, 7);
    state.v3 ^= state.v0;
    state.v2 += state.v1;
    state.v1 = std::rotl(state.v1, 13);
    state.v1 ^= state.v2;
    state.v2 = std::rotl(state.v2, 16);
}

[[gnu::always_inline]]
constexpr inline void step(State& state, uint32_t m) {
    state.v3 ^= m;
    sipround(state);
    sipround(state);
    state.v0 ^= m;
}

[[gnu::always_inline]]
constexpr inline uint32_t finalize(State& state) {
    state.v2 ^= 0xFF;
    sipround(state);
    sipround(state);
    sipround(state);
    sipround(state);
    return state.v1 ^ state.v3;
}

} // namespace halfsiphash

namespace halfsiphash::detail {

consteval uint32_t hash_bytes(uint32_t k0, uint32_t k1, uint8_t len) {
    State state{};
    init(state, k0, k1);

    uint32_t word = 0;
    for (uint8_t i = 0; i < len; ++i) {
        const uint32_t byte_idx = i % 4u;
        word |= static_cast<uint32_t>(i) << (8u * byte_idx);
        if (byte_idx == 3u) {
            step(state, word);
            word = 0;
        }
    }

    step(state, (static_cast<uint32_t>(len) << 24) | word);
    return finalize(state);
}

consteval bool verify_with_test_vector() {
    bool out = true;
    for (uint8_t len = 0; len < 64; len++) {
        uint32_t result = hash_bytes(0x03020100u, 0x07060504u, len);
        auto& v         = detail::vectors_hsip32[len];

        uint32_t expected = static_cast<uint32_t>(v[0]) | (static_cast<uint32_t>(v[1]) << 8) |
                            (static_cast<uint32_t>(v[2]) << 16) |
                            (static_cast<uint32_t>(v[3]) << 24);

        if (result != expected) {
            out = false;
        }
    }
    return out;
}

static_assert(verify_with_test_vector(), "HalfSipHash-2-4-32 failed official test vectors!");

} // namespace halfsiphash::detail
