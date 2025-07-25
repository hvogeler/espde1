# Shot Frame

**UUID**: `a010`

**Operations**: `R`

**Description**: --

#### Encoding

| Name         | Description | Type  | Binary Type | Parsed Type | How to Parse             | Description |
| ------------ | ----------- | ----- | ----------- | ----------- | ------------------------ | ----------- |
| frameToWrite |             | char  | Uint8       | number      |                          |
| flag         |             | char  | Uint8       | number      |                          | see Flag below |
| setVal       |             | char  | Uint8       | number      | `v => v / 16`            | SetVal is a 4.4 fixed point number, setting either pressure or flow rate, as per mode |
| temp         |             | char  | Uint8       | number      | `v => v / 2`             | Temperature in 0.5 C steps from 0 - 127.5 |
| frameLen     |             | char  | Uint8       | number      | `convertF817ToFloat`     | FrameLen is the length of this frame. It's a 1/7 bit floating point number as described in the F8_1_7 a struct |
| triggerVal   |             | char  | Uint8       | number      | `v => v / 16`            | Trigger value. Could be a flow or pressure |
| maxVol       |             | short | Uint16      | number      | `convertBottom10OfU10P0` | Exit current frame if the volume/weight exceeds this value. 0 means ignore |

#### Flag
| Flag        | Value | Description                                                           |
| ----------- | ----- | --------------------------------------------------------------------- |
| CtrlF       | 0x01  | Are we in Pressure or Flow priority mode?                             |
| DoCompare   | 0x02  | Do a compare, early exit current frame if compare true                |
| DC_GT       | 0x04  | If we are doing a compare, then 0 = less than, 1 = greater than       |
| DC_CompF    | 0x09  | Compare Pressure or Flow?                                             |
| TMixTemp    | 0x10  | Disable shower head temperature compensation. Target Mix Temp instead |
| Interpolate | 0x20  | Hard jump to target value, or ramp?                                   |
| IgnoreLimit | 0x40  | Ignore minimum pressure and max flow settings                         |

- DontInterpolate = 0, // Don't interpolate, just go to or hold target value
- CtrlP = 0,
- DC_CompP = 0,
- DC_LT = 0,
- TBasketTemp = 0 // Target the basket temp, not the mix temp

```ts
function convertF817ToFloat(value: number): number {
  const highBit = value & 128;
  return highBit === 0 ? value / 10 : value & 127;
}

function convertBottom10OfU10P0(value: number): number {
  return value & 1023;
}
```
