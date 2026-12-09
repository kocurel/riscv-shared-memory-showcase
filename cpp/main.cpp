// Copyright (c) 2026 Emilia Kozioł. All rights reserved.
// 
// CH32V203 Memory Controller main.cpp
// Showcases the project's file structure and the use of my
// minimal HAL implementation
 
#include "bsp/clocks.hpp"
#include "bsp/pins.hpp"
#include "bsp/reset.hpp"

#include "drivers/agents.hpp"
#include "drivers/cmd.hpp"
#include "drivers/mcu/afio.hpp"
#include "drivers/mcu/exti.hpp"
#include "drivers/mcu/pfic.hpp"
#include "drivers/mcu/spi.hpp"
#include "drivers/mcu/systick.hpp"
#include "drivers/mcu/timer2.hpp"
#include "drivers/mcu/uart.hpp"
#include "drivers/session_timer.hpp"
#include "drivers/shared_mem.hpp"
#include "drivers/spi_protocol.hpp"
#include "drivers/status_led.hpp"

#include <cstdint>

#include "arch/interrupts.hpp"

int main() {
    bsp::clocks::set_144mhz_clock();

    bsp::clocks::enable_peripheral_clocks();

    bsp::pins::setup_board_gpio();

    systick::init();

    timer2::init();
    status_led::init();
    status_led::on();

    agents::halt();
    agents::reset();

    uart::init();
    pfic::enable(pfic::Irq::Usart1);

    afio::set_exti_pin<afio::PortIdx::PA, 4>();
    exti::interrupt_enable<4>();
    exti::falling_edge_enable<4>();
    pfic::enable(pfic::Irq::Exti4);

    spi::init();

    core::enable_interrupts();

    uart::write("CH32V203\n\r");

    uint32_t reset_flags = bsp::read_and_clear_reset_flags();
    uart::write("RST: ");
    uart::puth32(reset_flags);
    uart::putc('\n');
    uart::flush();

    shared_mem::clear_shared_mem();

    systick::delay_ms(100);

    while (true) {
        status_led::update(systick::ticks(), systick::ms_to_ticks(500));
        cmd::update();
        char byte;
        while (protocol::rx_pop(&byte)) {
            while (!uart::putc(byte))
                ;
            if (byte == '\n') {
                break;
            }
        }
        uart::flush();
        auto state = shared_mem::get_state();
        uint32_t ticks_elapsed, us;
        switch (state) {
        case shared_mem::State::Done:
            agents::halt();
            ticks_elapsed = systick::ticks() - session_timer::session_start_ticks;
            us            = systick::ticks_to_us(ticks_elapsed);
            shared_mem::set_state(shared_mem::State::Idle);
            for (uint32_t i = 0; i < 32; i++) {
                if (auto res = shared_mem::get_result(i)) {
                    uart::puth8x(static_cast<uint8_t>(res.value()));
                    uart::putc(' ');
                }
            }
            uart::putc('\n');
            uart::write("Solution found\n");
            uart::write("Time elapsed (us): ");
            uart::puth32(us);
            uart::putc('\n');
            uart::flush();
            break;
        case shared_mem::State::Exhausted:
            agents::halt();
            ticks_elapsed = systick::ticks() - session_timer::session_start_ticks;
            us            = systick::ticks_to_us(ticks_elapsed);
            shared_mem::set_state(shared_mem::State::Idle);
            uart::write("No solution\n");
            uart::write("Time elapsed (us): ");
            uart::puth32(us);
            uart::putc('\n');
            uart::flush();
            break;
        default:
            break;
        }
    }
}
