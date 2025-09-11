# Table of meaningful memory registers

```
/*
 *  Memory Mapped Registers
 *
 *  RangeNum Position       Len  Desc
 *  -------- --------       ---  ----
 *         0 0x0000 0000     0x000F FFFF : Mapped to disk (external flash) operations (ie. First 1 MB are for flash)
 *         1 0x0080 0000      4  : RO HWConfig
 *         2 0x0080 0004      4  : RO Model
 *        19 0x0080 0008      4  : RO CPU Board Model * 1000. eg: 1100 = 1.1
 *        20 0x0080 000C      4  : RO v1.3+ Firmware Model (Unset = 0, DE1 = 1, DE1Plus = 2, DE1Pro = 3, DE1XL = 4, DE1Cafe = 5)
 *        21 0x0080 0010      4  : RO CPU Board Firmware build number. (Starts at 1000 for 1.3, increments by 1 for every build)
 *         3 0x0080 2800      4  : RT How many characters in debug buffer are valid. Accessing this pauses BLE debug logging.
 *         4 0x0080 2804 0x1000  : RT Last 4K of output. Zero terminated if buffer not full yet. Pauses BLE debug logging.
 *         5 0x0080 3804      4  : RT BLEDebugConfig. (Reading restarts logging into the BLE log)
 *         6 0x0080 3808      4  : RW Fan threshold.
 *         7 0x0080 380C      4  : RW Tank water threshold.
 *         8 0x0080 3810      4  : RW HeaterUp Phase 1 Flow Rate * 10
 *         9 0x0080 3814      4  : RW HeaterUp Phase 2 Flow Rate * 10
 *        10 0x0080 3818      4  : RW Water Heater Idle Temperature * 10
 *        11 0x0080 381C      4  : RO GHC Info Bitmask, 0x1 = GHC LED Controller Present, 0x2 = GHC Touch Controller_Present, 0x4 GHC Active, 0x80000000 = Factory Mode
 *        12 0x0080 3820      4  : Set preferred GHC manual control interface (TODO)
 *        13 0x0080 3824      4  : Set maximum pressure * 10 (TODO)
 *        14 0x0080 3828      4  : RW Target steam flow rate * 100. Valid range 0.6 - 0.8
 *        15 0x0080 382C      4  : RW Seconds of high steam flow * 100. Valid range 0.0 - 4.0. 0 may result in an overheated heater. Be careful.
 *        16 0x0080 3830      4  : RO Current serial number
 *        17 0x0080 3834      4  : RW Nominal Heater Voltage (120V or 230V)
 *        18 0x0080 3838      4  : RW HeaterUp Phase 2 Timeout * 10
 *        22 0x0080 383C      4  : RW Flow Estimation Calibration * 1,000,000. Valid range is 0.5 to 2.0
 *           0x0480 3848      4  : RW Flush timeout in seconds * 10
 */
```

This is a general purpose memory-reading-over-bluetooth mechanism, which allows us to add a lot more commands than Bluetooth would want us to.

To read, you send a bluetooth write with the address to read, and the number of bytes, to "0000A005-0000-1000-8000-00805F9B34FB"

For example:
queing MMR requesting read 'get_ghc_is_installed' 00 bytes of firmware data from 80 38 1C with '00 80 38 1C 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00'

where the first two bytes are
00=4 bytes
01=8 bytes
02=12 bytes
03=16 bytes

the results are a read of the DE1's memory.

Depending on what you're reading, the data might be formatted in different ways.

For example, reading these 3 things at once (12 bytes), the results are 3 sets of little-endian, 4 byte unsigned integers:

MMR recv read: '0C 80 00 08 14 05 00 00 03 00 00 00 71 04 00 00 00 00 00 00'
MMRead: CPU board model: '1300'
MMRead: machine model: '3'
MMRead: firmware version number: '1137'
Here is code to do this parsing:

## Writing to memory

t's also possible to write to memory addresses, and the DE1 uses that quite a bit for things like the water tank-preheat-temperature

MMR writing 04 bytes of firmware data to 80 38 08 with value 3C :
04 80 38 08 3C 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00

Note that you should write to A006:
0000A006-0000-1000-8000-00805F9B34FB

Writing Steam Flow rate:

```
2025-08-25 14:39:31.655 INFO: de1_comms: HEAD (4) >>> set_steam_flow
2025-08-25 14:39:31.726 INFO: de1_comms: DEQ (4) >>> set_steam_flow:  WriteToMMR 0x04 0x80 3828 payload: 50 00 ... 00 (16 bytes)
```

Payload 50 = 0.8. H50 = Dec 80. 80/100 = 0.8
Payload 5a = 0.9. H5a = Dec 90. 90/100 = 0.9
