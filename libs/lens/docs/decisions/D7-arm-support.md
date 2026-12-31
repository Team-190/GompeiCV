# D7: x86-64 and 64-bit ARM Linux

**Status:** accepted, 2026-12-28

## Decision

The library builds and is tested on x86-64 (Ubuntu and Windows) and on 64-bit ARM Linux.

## Why

- GompeiVision is developed on an Orange Pi 5, and Ground Truth's camera nodes are Raspberry Pi 5s. Both are 64-bit ARM.
- WPILib publishes the pinned OpenCV (4.10.0-3) for it, as `linuxarm64`, with every module we use.

## Not chosen

- **x86-64 only:** boards could still read saved calibrations, but not use the lens models or calibrate.
- **32-bit ARM and Windows on ARM:** nothing we use needs them.

## Consequences

- CI builds and tests every Linux preset on both processors. GitHub's ARM runners are free for public repos; in a private one they use paid minutes.
- A new OpenCV version needs its `linuxarm64` hash in `versions.json` too.
- The desktop app's packages stay x86-64 unless someone needs otherwise.
