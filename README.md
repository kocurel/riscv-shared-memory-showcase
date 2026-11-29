# Multi-Core RISC-V Shared Memory System (Showcase)

Hardware, programmable logic, and low-level C++20 modules
for a multi-core RISC-V system solving graph k-coloring over a shared,
integrity-verified SPI memory bus.

**Note** This is a public preview of my engineering thesis project.
It contains selected hardware files, RTL, C++20 modules, and bus verification captures.
Full firmware and HIL test suite will be published after the defense.

---

## System Architecture

* **Compute Nodes (4x WCH CH32V003):** Independent RISC-V microcontrollers executing a non-recursive backtracking k-coloring solver over a shared problem state.
* **Bus Arbiter (Microchip ATF1508ASV CPLD):** Synthesizable non-preemptive round-robin arbiter managing shared SPI bus access with one-hot state self-healing.
* **Memory Controller (WCH CH32V203):** Custom SPI slave controller handling shared SRAM access, frame authentication, and integrity verification.
* **HIL & Bus Verification (RP2040 + PulseView):** Dedicated RP2040 PIO hardware sniffer streaming parallel `MOSI:MISO` captures at 2 Mbps alongside logic analyzer verification.

---

## Hardware & Prototype

| Top 3D Render | Physical HIL Testbed |
| :---: | :---: |
| ![PCB Top Render](hardware/3d-top.png) | ![Hardware Setup](hardware/setup-picture.jpg) |

* **Schematics & PCB Layout:** Full KiCad 9 schematics and 2D/3D board views are available in [`hardware/`](hardware/) (`schematic.pdf`, `pcbnew.png`, `3d-top.png`, `3d-bottom.png`).

---

## Verification

### Physical Layer & Framing (`PulseView` @ 24 MHz)
Captured SPI transaction showing command header (`0x18`), payload length (`0x0E`), ASCII payload (`"Hello there!"`), and a 32-bit integrity tag (`2A 2F F4 7D`):

![PulseView SPI Frame](debugging/pulseview-spi-frame.png)

### SPI Bus Sniffer (`RP2040` PIO @ 2 Mbps)
Real-time parallel `MOSI:MISO` capture of frames transmitted by all four RISC-V agents over the shared SPI bus, each authenticated with a 32-bit HalfSipHash MAC:

![RP2040 Sniffer Logs](debugging/sniffer-logs.png)

---

## Repository Structure

```text
.
├── cpp
│   ├── coloring.hpp     # Iterative k-coloring solver with consteval unit tests
│   └── gpio.hpp         # Compile-time C++20 GPIO driver
├── verilog
│   └── arbiter.v        # Non-preemptive round-robin CPLD bus arbiter
├── hardware
│   ├── 3d-bottom.png        # 3D render (bottom)
│   ├── 3d-top.png           # 3D render (top)
│   ├── pcbnew.png           # PCB routing overview (PCB Editor screen capture)
│   ├── schematic.pdf        # Full electrical design schematic
│   └── setup-picture.jpg    # Picture of the assembled prototype 
├── spi-frame
│   ├── ch32v203-logs.png        # 24 MHz logic analyzer capture of an SPI frame
│   ├── pulseview-spi-frame.png  # RP2040 PIO sniffer output (parallel MOSI:MISO)
│   └── sniffer-logs.png         # CH32V203 telemetry log
└── LICENSE
````
