This repository reproduces an LCD crash / hang issue observed with EVE smart displays.

## Expected behavior

The application periodically writes a variable amount of text to the display. The display list size ranges from 44 bytes to slightly more than 8 KB, then rolls over to 44 bytes again. The LCD is expected to handle display lists of up to 8 KB and recover gracefully from an overflow so that normally sized lists render correctly again.

A bad font handle is sometimes sent to demonstrate successful recovery from a different error state.

# Observed behavior

- The library fails to process display lists larger than 4 KB, despite an expected limit of 8 KB.
- When a display list exceeds this limit, execution crashes and ESP restarts.
- The issue is neither detected nor resolved by section _"5.7 Coprocessor Faults"_ of the _"BT81X Series Programming Guide"_.

### Required hardware

- ESP32 (chip revision: v3.1)
- [Riverdi RVT50HQBNWC00-B LCD](https://riverdi.com/product/eve4-intelligent-display-rvt50hqbnwc00-b-5-inch-projected-capacitive-touch-panel-optical-bonding-uxtouch) connected according to [platform.h](./components/libevepp/src/riverdi/platform.h)
- Serial ESP flasher

### Required software

Building and flashing were tested on Linux. The required software environment is defined by the Makefile and helper scripts, which can bootstrap a clean CI/CD environment.
