This repository reproduces an LCD crash / hang issue observed with EVE smart displays.

## Expected behavior

The application periodically writes a variable amount of text to the display. The display list size ranges from 44 bytes to slightly more than 8 KB, then rolls over to 44 bytes again. The LCD is expected to handle display lists of up to 8 KB and recover gracefully from an overflow so that normally sized lists render correctly again.

A bad font handle is sometimes sent to demonstrate successful recovery from a different error state.

# Observed behavior

- The library fails to process display lists larger than 4 KB, despite an expected limit of 8 KB.
- When a display list exceeds this limit, execution crashes and ESP restarts.
- The issue is neither detected nor resolved by section _"5.7 Coprocessor Faults"_ of the _"BT81X Series Programming Guide"_.

## `depends_on_content` branch

This branch demonstrates that displaying different content makes the symptoms disappear. Although this is not an acceptable long-term solution, as runtime UI is non deterministic, it suggests that the bug may be related to the exact size of the overflow.

## `possible_memory_corruption` branch

This branch contains a patch that allows the production firmware to run past initialization with the LCD physically disconnected. This is important during manufacturing. For reasons that are not yet understood, this turns the original crashing issue into an infinite-loop hang, even though the applied changes should be ineffective by the time the issue occurs.

The next commit, _"double inverts"_ the boolean logic in the condition and stored state. This should have no effect on code execution, but it does, turning the infinite-loop hang back into a crash.
This suggests that the bug may be related to memory corruption, as the boolean controlling the state is placed immediately after the `spi_device_handle_t spi;` struct.

## `infinite_loop_detection` branch

This branch introduces a patch to Riverdi's driver to escape infinite-loops. Such incidents are detected and we try to recover the LCD manually by `PD_N` pin and _Reset command_. This however fails, and all read operation on the SPI bus returns 0x00.

### Required hardware

- ESP32 (chip revision: v3.1)
- [Riverdi RVT50HQBNWC00-B LCD](https://riverdi.com/product/eve4-intelligent-display-rvt50hqbnwc00-b-5-inch-projected-capacitive-touch-panel-optical-bonding-uxtouch) connected according to [platform.h](./components/libevepp/src/riverdi/platform.h)
- Serial ESP flasher

### Required software

Building and flashing were tested on Linux. The required software environment is defined by the Makefile and helper scripts, which can bootstrap a clean CI/CD environment.
