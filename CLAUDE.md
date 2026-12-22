# CAN-USB-adapter

Isolated USB-C to CAN FD adapter with a male DB9 connector (like PEAK or Kvaser), for personal use.
STM32G474RET6, isolated CAN transceiver, MCU-switchable termination, firmware updated over USB
from a desktop app. Level: Project. Phase: exploring (hardware v0, firmware, desktop app).

## Where things live
- `Hardware/CAN_USB_AdapterV0/`: KiCad project. The schematic is the source of truth for the pin
  map and the parts list; don't copy either into other documents.
- `Firmware/`: STM32CubeMX project, C, built with CMake (VS Code STM32 extension).
- Desktop app: its own repository, Sdeslo/CAN-Monitoring-app.
- Work items: GitHub issues on `origin` (Sdeslo/CAN-USB-adapter).

## Decisions
- Firmware is our own, in C with CubeMX (user's choice, 2026-11-30), not CANnectivity (Zephyr,
  `gs_usb`). Revisit if the goal becomes "a working adapter fast".
- CubeMX owns pins and clocks (`.ioc`). Generated folders (`Core/`, `Drivers/`, `Middlewares/`,
  `USB_Device/`, `cmake/stm32cubemx/`) are edited only inside `USER CODE` blocks. Our CMake
  sources go in the top-level `CMakeLists.txt`, which CubeMX generates once and never
  overwrites (its own header says so). Changing the CubeMX project location or name once wiped
  our uncommitted files in `Firmware/`: commit before doing that.

- PC protocol is SLCAN with CANable 2.0's CAN FD letters (user's choice, 2026-12-19), because
  python-can and SavvyCAN already speak it; `Firmware/app/slcan.h` is the contract. Revisit if
  text over USB can't keep up with the bus.

## Current direction (not decided; revisit if it costs more than it gives)
- Hexagonal-light layout, 2026-12-01: `app/` core logic with no ST headers, `ports/` headers for
  what the core needs, `adapters/` ST implementations, `test/` PC tests with fakes. Ports are
  swapped at link time, not with function pointers. Why: test the protocol logic without the
  board, and swap the host protocol later (virtual serial port first, `gs_usb` after).
- Firmware updates through the ST ROM bootloader (software jump), BOOT0 button as recovery.

## Hardware constraint worth knowing
- Only U2 (transceiver), U3 (termination relay) and U5 (DC-DC) cross the isolation barrier.
  `Hardware/CAN_USB_AdapterV0/CAN_USB_AdapterV0.kicad_dru` finds the CAN side by net name, and
  some names come from reference designators (`Net-(J2-PAD)`, `Net-(R4-Pad2)`, `Net-(R8-Pad2)`).
  After renumbering parts, update that rule and re-run DRC.

## Build and test (from `Firmware/`)
- Firmware: `cmake --preset Debug`, then `cmake --build --preset Debug`. Needs `arm-none-eabi-gcc`
  (the one bundled with STM32CubeIDE works) and `ninja` on PATH.
- PC tests of `app/` against fakes, no board needed:
  `cmake -S test -B build/test -G Ninja -DCMAKE_C_COMPILER=C:/MinGW/bin/gcc.exe`, then
  `cmake --build build/test`, then `ctest --test-dir build/test --output-on-failure`.

## Formatting
Format only our code, never ST or CubeMX code (PowerShell, from `Firmware/`):
`Get-ChildItem app,ports,adapters,test -Recurse -Include *.c,*.h | ForEach-Object { clang-format -i $_.FullName }`

Update this file in the same change as any decision it records.
