# Our abstraction layer for EVE smart displays

Riverdi's own libraries were chosen, due to working out of the box. Unfortunately they are not well maintained (no active community, code duplications between repos, code misaligned between layers) and has issues when building with cpp. For this reason (and later on completely rework them) I've decided to not to use subrepos, but manually copy files.

### Components

- `src/riverdi` files grabbed from https://github.com/riverdi/riverdi-eve-demo-esp32 @ c7c26c1bec65940239ecd6449d40ea678c49d841
- Everything else internally developed

#### Alternatives

- https://github.com/jamesbowman/gd2-lib
- https://github.com/RudolphRiedel/FT800-FT813/
- https://github.com/jamesbowman/gd2-lib

# Docs

CONNECTIONS
-----------

For different chip the connections may be different - please check *main/platform.h* file for specific pinouts.

|  RiBUS connector    | ESP32 |
| ---- | ----- |
| VDD  | 3.3V  |
| GND  | GND   |
| SCLK | 19    |
| MISO | 25    |
| MOSI | 23    |
| CS   | 21    |
| INT  | 5     |
| PD   | 18    |

COMPILATION
-----------


### Bridgetek references
