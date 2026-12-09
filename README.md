# Multi-Core RISC-V Shared Memory System (Showcase)

Hardware, programmable logic, and low-level C++20 modules
for a multi-core RISC-V system solving graph k-coloring over a shared,
integrity-verified SPI memory bus.

> **Note:** This is a public preview of my engineering thesis project.
It contains selected hardware files, RTL, C++20 modules, and bus verification captures.
Full firmware and tests will be published after the defense.

| Top 3D Render | Bottom 3D Render | Assembled Prototype |
| :---: | :---: | :---: |
| <img src="hardware/3d-top.png" alt="PCB Top Render" height="220"> | <img src="hardware/3d-bottom.png" alt="PCB Bottom Render" height="220"> | <img src="hardware/setup-picture.jpg" alt="Hardware Setup" height="220"> |

- **Schematics & PCB Layout:** Full KiCad 9 schematics and 2D/3D board views are available in [`hardware/`](hardware/) (`schematic.pdf`, `pcbnew.png`, `3d-top.png`, `3d-bottom.png`).

---

## Project Status

The custom 4-layer PCBA is assembled and operational, with core bus arbitration, framing, and sniffing verified on hardware:

* **Completed & Verified on Hardware:**
  * Custom 4-layer PCB design and PCBA assembly
  * Non-preemptive round-robin SPI bus arbiter in Verilog (`ATF1508ASV` CPLD)
  * Bare-metal C++20 peripheral drivers and iterative bitmask k-coloring solver (`consteval`-tested)
  * Master-to-slave SPI framing (CH32V003 -> CH32V203) with 32-bit HalfSipHash MAC authentication
  * High-speed parallel `MOSI:MISO` bus sniffer on `RP2040` PIO
  * Bidirectional SPI read/write framing with `0xFE` sync-token turnaround to decouple MISO reads from slave execution jitter
* **Currently In Progress:**
  * HalfSipHash MAC signing for slave read responses
  * Multi-agent synchronization for distributed graph k-coloring over shared memory
  * Hardware fault-injection triggers (`RP2040` + `CPLD`) and automated Python/Pytest test suite

---

## Project Overview

The main goal of this project was to design and verify shared-memory firmware for a microcontroller.
Emulating shared memory in firmware makes it possible to enforce data framing and verify integrity on the fly using a checksum or a MAC signature.

### Compute & Memory Architecture
* **Memory Controller (`WCH CH32V203`):** Chosen for its low unit cost, 144 MHz system clock,
and RISC-V architecture, handling shared SRAM emulation and frame integrity verification.
* **Compute Agents (`4x WCH CH32V003`):** Used to generate realistic multi-master bus load
and solve a distributed graph k-coloring workload. The CH32V003 shares the same core peripheral
and register design with its larger sibling, the CH32V203, allowing low-level drivers to be reused across both targets.

### Sniffing & Fault-Injection Platform
* **Bus Interconnect & Fault Injection (`Microchip ATF1508ASV CPLD`):** Acts as the central interconnect
and bus arbiter between all microcontrollers. Routing the bus through a CPLD enables safe hardware fault
injection by directly manipulating SPI bit states on the fly.
* **High-Speed Sniffing (`Raspberry Pi RP2040`):** Uses the RP2040 PIO peripheral for deterministic, high-frequency
sampling of the SPI lines, streaming captured traffic to the host PC over UART and coordinating fault-injection triggers.
* **Domain Separation (`WCH CH342F`):** Both the CH32V203 memory controller (DUT) and the RP2040 sniffer connect to the host
PC via independent hardware-flow-controlled UART channels through a dual-channel CH342F USB-UART bridge.
This separation allows direct, real-time comparison between expected memory telemetry and raw bus captures during fault-injection runs.

### Custom 4-Layer PCB
The hardware is integrated on a custom 4-layer PCB featuring dedicated debug and programming interfaces:
* **8-Channel Logic Analyzer header** for physical-layer timing verification
* **JTAG interface** for programming the ATF1508ASV CPLD
* **SWD + UART interface** for the RP2040
* **Multiplexed WCH-LinkE interface** capable of flashing all five CH32 microcontrollers with programmable target switching controlled by the RP2040
* **Dual-channel USB-UART (`CH342F`)** providing isolated telemetry links to both the CH32V203 and the RP2040

---

## Verification
### Physical Layer & Framing (`PulseView` @ 24 MHz)
Captured SPI transaction showing command header (`0x18`), payload length (`0x0E`), ASCII payload (`"Hello there!"`), and a 32-bit integrity tag (`2A 2F F4 7D`):

![PulseView SPI Frame](spi-frame/pulseview-spi-frame.png)

### End-to-End Bus Sniffing & Memory Telemetry (`RP2040` PIO + `CH32V203`)
Synchronized split-view capture correlating physical bus traffic with memory controller telemetry in real time:
- **Left (`RP2040` PIO):** Parallel `MOSI:MISO` bus capture showing MAC-authenticated log and write transactions (`0x08`, `0x09`)
followed by a read transaction (`0x0A`) with `0xFE` sync-token turnaround returning an incrementing 32-bit counter (`0x00000785`, `0x00000786`, ...).
- **Right (`CH32V203`):** Isolated UART telemetry confirming MAC verification and matching shared-memory operations (`Write0x00000785`, `Read0x00000785`).

![RP2040 Sniffer and CH32V203 Telemetry](spi-frame/read-write.png)

---

## Repository Structure

```text
.
├── cpp
│   ├── coloring.hpp            # Iterative k-coloring solver with consteval unit tests
│   ├── halfsiphash.hpp         # HalfSipHash-2-4-32 MAC with consteval vector tests
│   ├── vector_halfsiphash.hpp  # Official HalfSipHash-2-4-32 reference test vectors
│   ├── gpio.hpp                # Compile-time C++20 GPIO driver
│   └── main.cpp                # Memory controller entry point and main loop
├── verilog
│   └── arbiter.v        # Non-preemptive round-robin CPLD bus arbiter
├── pio
│   └── sniff.pio        # RP2040 PIO SPI sniffer state machine
├── hardware
│   ├── 3d-bottom.png        # 3D render (bottom)
│   ├── 3d-top.png           # 3D render (top)
│   ├── pcbnew.png           # PCB routing overview (PCB Editor screen capture)
│   ├── schematic.pdf        # Full electrical design schematic
│   └── setup-picture.jpg    # Picture of the assembled prototype 
├── spi-frame
│   ├── ch32v203-logs.png        # CH32V203 telemetry log
│   ├── pulseview-spi-frame.png  # 24 MHz logic analyzer capture of an SPI frame
│   ├── read-write.png           # SPI read and write operations
│   └── sniffer-logs.png         # RP2040 PIO sniffer output (parallel MOSI:MISO)
└── LICENSE
```
