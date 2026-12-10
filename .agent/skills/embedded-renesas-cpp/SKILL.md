---
name: embedded-renesas-cpp
description: >-
  Deterministic embedded C++ and Arduino UNO R4 WiFi (Renesas RA4M1) development rules,
  including arduino-cli builds, ISR design (< 1 ms), Hardware Watchdog (WDT), static RAM
  circular queues without heap String allocation, and galvanic isolation (4N35).
---

# Embedded Systems & Arduino UNO R4 WiFi (`embedded-renesas-cpp`)

Use this skill whenever authoring, refactoring, reviewing, or compiling firmware for the **Arduino UNO R4 WiFi** (`arduino:renesas_uno:unor4wifi`, Renesas RA4M1 ARM Cortex-M4 + ESP32-S3).

## 1. Memory & Deterministic C++ Rules (24/7 Uptime)
- **Zero Dynamic Allocation:** Never use Arduino `String`, `std::string`, `malloc`, `calloc`, or `new`. Heap fragmentation crashes 24/7 embedded monitors.
- **Fixed-Size Buffers:** Format JSON payloads, HTTP requests, and Telegram alerts using `char buf[N]` with `snprintf(buf, sizeof(buf), ...)` and `strncpy(..., sizeof(...) - 1)` followed by explicit `'\0'` termination.
- **Flash String Literals:** Wrap constant `Serial.print()` / `Serial.println()` messages in `F("...")` to conserve the 32 KB SRAM budget.
- **Static Circular Queues:** Store offline telemetry events in statically allocated ring buffers (`struct EventoEnergia colaEventos[CAPACIDAD_COLA]`) with explicit `head`, `tail`, and `count` indices.

## 2. Real-Time Interrupts (ISR) & Hardware Interface
- **Sub-Millisecond Execution:** Keep `attachInterrupt(digitalPinToInterrupt(PIN), isr, CHANGE)` handlers under `< 1 ms`.
- **Forbidden inside ISR:** No `Serial`, no `delay()`, no TLS/Wi-Fi calls, no floating-point math. Only fast GPIO reads/writes, `millis()` software debounce (`>= 25 ms`), and `volatile` state variables.
- **Critical Sections in `loop()`:** When copying multi-byte `volatile` timestamps (`unsigned long tInicioCorte`, `tFinCorte`) in `loop()`, guard the read block with `noInterrupts()` / `interrupts()`.
- **Galvanic Isolation & Fast Bleeder:** Never bridge `GND` across the `4N35` optocoupler barrier. Ensure the monitored `5 V` DC witness rail includes a fast-discharge load (`220 Ω + LED`) so charger capacitors do not delay outage detection.

## 3. Hardware Watchdog & Network Resilience
- **Hardware WDT:** Initialize `WDT.begin(5500)` in `setup()` and call `WDT.refresh()` at the start of `loop()` and inside every bounded network wait loop (`WiFi.begin` polling and `WiFiSSLClient` response loops).
- **Bounded Timeouts:** Limit Wi-Fi association loops (`<= 10 s`) and TLS read loops (`<= 4 s`). Reset the Wi-Fi module after `MAX_FALLOS_RED` (`3`) consecutive HTTPS failures.

## 4. `arduino-cli` Compilation & Verification
```bash
arduino-cli core update-index
arduino-cli core install arduino:renesas_uno
arduino-cli compile --fqbn arduino:renesas_uno:unor4wifi firmware/monitor_energia_v2_1
```
