// Copyright (c) 2026 Emilia Kozioł. All rights reserved.
//
// Iterative backtracking k-coloring solver for CH32V003.
//
// Uses bitmask adjacency representation (up to 32 graph vertices)
// to avoid recursion and minimize RAM footprint. Includes compile-time
// unit tests executed via consteval and static_assert.

#pragma once

#include <array>
#include <cstdint>
#include <span>

namespace coloring::detail {

inline constexpr uint8_t INVALID_COLOR = 0xFF;
inline constexpr bool
check_collision(const uint32_t v, const uint32_t color,
                const std::span<const uint32_t> adj_matrix,
                const std::span<const uint8_t> coloring) noexcept {
    for (uint32_t u = 0; u < v; u++) {
        if ((adj_matrix[v] & (1u << u)) != 0 && color == coloring[u]) {
            return true;
        }
    }
    return false;
}
} // namespace coloring::detail

namespace coloring {

constexpr inline bool solve(const std::span<const uint32_t> adj_matrix,
                            const std::span<uint8_t> coloring,
                            const uint32_t colors,
                            const uint32_t start = 0) noexcept {
    uint32_t n = adj_matrix.size();
    if (n > 32 || coloring.size() < n || colors == 0 || start > n) {
        return false;
    }

    // verify the prefix
    for (uint32_t p = 0; p < start; p++) {
        if (coloring[p] >= colors ||
            detail::check_collision(p, coloring[p], adj_matrix, coloring)) {
            return false;
        }
    }

    for (uint32_t i = start; i < n; i++) {
        coloring[i] = detail::INVALID_COLOR;
    }

    uint32_t v = start;
    while (v < n) {
        // INVALID_COLOR (0xFF) wraps around to 0 on unsigned + 1
        uint8_t next_color = coloring[v] + 1;

        coloring[v] = detail::INVALID_COLOR;
        while (next_color < colors) {
            bool collision =
                detail::check_collision(v, next_color, adj_matrix, coloring);

            if (!collision) {
                coloring[v] = next_color;
                break;
            } else {
                next_color++;
            }
        }

        bool dead_end = (coloring[v] == detail::INVALID_COLOR);
        if (dead_end) {
            if (v == start) {
                return false;
            }
            v--;
        } else {
            v++;
        }
    }
    return true;
}
} // namespace coloring

namespace coloring::test {

template <uint32_t N>
struct Graph {
    static constexpr uint32_t size = N;
    std::array<uint32_t, N> adj_matrix;
};

inline constexpr Graph<3> k3{{
    0x06, // A -> B, C
    0x05, // B -> A, C
    0x03  // C -> A, B
}};

inline constexpr Graph<4> p4_backtrack{{
    0x04, // A -> C
    0x08, // B -> D
    0x09, // C -> A, D
    0x06  // D -> B, C
}};

inline consteval bool is_valid(const std::span<const uint32_t> adj_matrix,
                               const std::span<const uint8_t> coloring,
                               const uint32_t colors) {
    uint32_t n = adj_matrix.size();
    if (coloring.size() < n) {
        return false;
    }
    for (uint32_t v = 0; v < n; v++) {
        if (coloring[v] >= colors) {
            return false;
        }
        for (uint32_t u = 0; u < n; u++) {
            if ((adj_matrix[v] & (1u << u)) != 0) {
                if (coloring[v] == coloring[u]) {
                    return false;
                }
            }
        }
    }
    return true;
}

inline consteval bool test_coloring_sat_p4_backtrack() {
    constexpr uint32_t colors = 2;
    uint8_t coloring[p4_backtrack.size]{};
    return solve(p4_backtrack.adj_matrix, coloring, colors) &&
           is_valid(p4_backtrack.adj_matrix, coloring, colors);
}

inline consteval bool test_coloring_unsat_k3() {
    constexpr uint32_t colors = 2;
    uint8_t coloring[k3.size]{};
    return !solve(k3.adj_matrix, coloring, colors);
}

inline consteval bool test_coloring_sat_k3() {
    constexpr uint32_t colors = 3;
    uint8_t coloring[k3.size]{};
    return solve(k3.adj_matrix, coloring, colors) &&
           is_valid(k3.adj_matrix, coloring, colors);
}

inline consteval bool test_is_valid_k3() {
    constexpr uint8_t coloring[k3.size]{0, 1, 2};
    return is_valid(k3.adj_matrix, coloring, 3);
}

inline consteval bool test_is_valid_k3_collision() {
    constexpr uint8_t coloring[k3.size]{0, 1, 0};
    return !is_valid(k3.adj_matrix, coloring, 3);
}

inline consteval bool test_is_valid_p4_color_oob() {
    constexpr uint8_t coloring[p4_backtrack.size]{0, 1, 2, 0};
    return !is_valid(p4_backtrack.adj_matrix, coloring, 2);
}

inline consteval bool test_is_valid_p4_color() {
    constexpr uint8_t coloring[p4_backtrack.size]{0, 1, 1, 0};
    return is_valid(p4_backtrack.adj_matrix, coloring, 2);
}
inline consteval bool test_coloring_prefix_invalid() {
    constexpr uint32_t colors = 2;
    uint8_t coloring[p4_backtrack.size]{0, 0, 0, 0};
    return !solve(p4_backtrack.adj_matrix, coloring, colors, 3);
}

inline consteval bool test_coloring_prefix_valid() {
    constexpr uint32_t colors = 2;
    uint8_t coloring[p4_backtrack.size]{0, 1, 1, 0};
    return solve(p4_backtrack.adj_matrix, coloring, colors, 3) &&
           is_valid(p4_backtrack.adj_matrix, coloring, colors);
}

static_assert(test_coloring_prefix_invalid(),
              "Solver accepted conflicting prefix");
static_assert(test_coloring_prefix_valid(), "Solver rejected valid prefix");

static_assert(test_is_valid_k3(), "Validation function false negative");
static_assert(test_is_valid_k3_collision(),
              "Validation function false positive");
static_assert(test_is_valid_p4_color(), "Validation function false negative");
static_assert(test_is_valid_p4_color_oob(),
              "Validation function improper color bounds checking");

static_assert(test_coloring_sat_p4_backtrack(),
              "Coloring function backtrack fail");
static_assert(test_coloring_unsat_k3(),
              "Coloring function didn't fail on an unsolvable graph");
static_assert(test_coloring_sat_k3(),
              "Coloring function failed on a solvable K3 graph");

} // namespace coloring::test
