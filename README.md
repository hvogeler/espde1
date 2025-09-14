# initialize shell for esp-idf:

. /Users/hvo/esp/v5.4.1/Esp-idf/export.sh

. /Users/hvo/esp/esp-idf/export.sh

# Notes for programmin on my MAC

use UART to flash
select interface first: /dev/cu.usbmodem101 or /dev/tty.usbmodem101

# heap_caps_malloc() causes stack overflow

If after allocating SPIRAM memory with heap_caps_malloc() the esp32 crashes, it may be that the stack of the
task doing the heap_caps_malloc() is exhausted. Check by using plain malloc() instead. If malloc() works, increase
stack size.

```
Guru Meditation Error: Core  1 panic'ed (LoadProhibited). Exception was unhandled.

Core  1 register dump:
PC      : 0x40391637  PS      : 0x00060533  A0      : 0x8038f1c4  A1      : 0x3fced410
--- 0x40391637: xTaskRemoveFromEventList at /Users/hvo/esp/v5.4.1/esp-idf/components/freertos/FreeRTOS-Kernel/tasks.c:3895
A2      : 0x3fcaefe4  A3      : 0x00000000  A4      : 0x00000000  A5      : 0x00000001
A6      : 0x00000001  A7      : 0x3fcc4a9c  A8      : 0x00000000  A9      : 0x3fcc4ab4
A10     : 0x3fcc4ab4  A11     : 0xffffffff  A12     : 0x0347e3b9  A13     : 0x00060523
A14     : 0xb33fffff  A15     : 0x0000abab  SAR     : 0x00000003  EXCCAUSE: 0x0000001c
EXCVADDR: 0x00000004  LBEG    : 0x400570e8  LEND    : 0x400570f3  LCOUNT  : 0xffffffff

```
