// Copyright (c) 2026 Emilia Kozioł. All rights reserved.
//
// Compile-time GPIO driver for CH32V003.
//
// Calculates register masks at compile time and uses BSHR for atomic
// pin set/reset operations without runtime overhead.\
// 
// Example usage:
// constexpr gpio::PinSettings led{.index = 1, .port = gpio::Port::A,
//                                 .conf = gpio::Config::OutPP, .mode = gpio::Mode::SlewSlow};
// gpio::init<led>();
// gpio::set<led>();

#pragma once

#include "ch32v003hw.h"

#include <cstdint>

namespace gpio {

enum class Level : bool { Low = false, High = true };

enum class Port : uintptr_t { A = GPIOA_BASE, C = GPIOC_BASE, D = GPIOD_BASE };

enum class Config : uint32_t {
    InAnalog = 0UL,
    InFloat  = 1UL,
    InPull   = 2UL,
    OutPP    = 0UL,
    OutOD    = 1UL,
    AFPP     = 2UL,
    AFOD     = 3UL
};

enum class Mode : uint32_t {
    Input      = 0UL,
    SlewNormal = 1UL,
    SlewSlow   = 2UL,
    SlewFast   = 3UL
};

struct PinSettings {
    uint32_t index;
    Port port;
    Config conf;
    Mode mode;
    Level level = Level::Low;
};

template <PinSettings pin>
    requires(pin.index < 8)
[[gnu::always_inline]]
inline void init() {
    constexpr uint32_t reset_mask = 0x0F << (4 * pin.index);
    constexpr uint32_t mode       = (static_cast<uint32_t>(pin.conf) << 2) |
                              static_cast<uint32_t>(pin.mode);
    constexpr uint32_t mode_mask = mode << (4 * pin.index);

    GPIO_TypeDef* port = reinterpret_cast<GPIO_TypeDef*>(pin.port);

    port->CFGLR = (port->CFGLR & ~reset_mask) | mode_mask;
    port->BSHR  = 1UL << (pin.index + (pin.level == Level::High ? 0 : 16));
}

template <PinSettings pin>
    requires(pin.index < 8)
[[gnu::always_inline]]
inline void set() {
    auto* port = reinterpret_cast<GPIO_TypeDef*>(pin.port);
    port->BSHR = 1UL << pin.index;
}

template <PinSettings pin>
    requires(pin.index < 8)
[[gnu::always_inline]]
inline void clear() {
    auto* port = reinterpret_cast<GPIO_TypeDef*>(pin.port);
    port->BSHR = 1UL << (pin.index + 16);
}

template <PinSettings pin>
    requires(pin.index < 8)
[[gnu::always_inline]]
inline Level read() {
    auto* port = reinterpret_cast<GPIO_TypeDef*>(pin.port);
    return (port->INDR & (1UL << pin.index)) == 0 ? Level::Low : Level::High;
}

} // namespace gpio
