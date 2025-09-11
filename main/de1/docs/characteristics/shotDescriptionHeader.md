# Shot Description Header

**UUID**: `a00f`

**Operations**: --

**Description**: --

#### Encoding

| Name                    | Description | Type | Binary Type | Parsed Type | How to Parse  | Description |
| ----------------------- | ----------- | ---- | ----------- | ----------- | ------------- | ----------- |
| headerV                 |             | char | Uint8       | number      |               | set to 1    |
| numberOfFrames          |             | char | Uint8       | number      |               |
| numberOfPreinfuseFrames |             | char | Uint8       | number      |               |
| minimumPressure         |             | char | Uint8       | number      | `v => v / 16` | In flow priority modes, this is the minimum pressure we'll allow |
| maximumFlow             |             | char | Uint8       | number      | `v => v / 16` | In pressure priority modes, this is the maximum flow rate we'll allow |
