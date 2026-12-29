# Stage 3: camera capture

> **Status:** not started. The interface and backends need no earlier stage. The live session test needs Stage 2. Design: [Camera capture](../CAPTURE.md).

## Goal

List, open and read cameras the same way on Ubuntu and Windows, and run a guided session with a real one.

## Deliverables

- The camera interface
- A playback backend that reads a folder of pictures
- Linux and Windows backends
- Camera ids that say what they're based on

## Tasks

1. **[library]** The interface: listing, modes, frames, controls and errors.
2. **[library]** Playback, and the interface's tests against it, including unplugging.
3. Settle the [backends](../CAPTURE.md#backends). Try listing, turning autofocus off and unplugging with the real cameras first.
4. **[library]** The Linux backend.
5. **[library]** The Windows backend.
6. **[library]** Feed frames to a session, waiting until the board is still before taking a picture.
7. **[support]** Any new system libraries in CMake, `versions.json` and the setup scripts.

## Tests that must exist

The capture row in [Testing and CI](../TESTING-AND-CI.md#unit-tests), a guided session through playback, and the [manual hardware checks](../TESTING-AND-CI.md#manual-hardware-checks).

## Exit criteria

- [ ] Both test cameras can be listed, opened and read on Ubuntu and Windows.
- [ ] Unplugging a camera gives an error, never a hang, and it can be opened again afterwards.
- [ ] A guided calibration with a real camera meets the target √EME on both platforms.
