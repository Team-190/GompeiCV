# Stage 3: adoption

> **Status:** not started. Design: [Integration](../INTEGRATION.md).

## Goal

Both projects detect tags through GompeiDetect.

## Tasks

1. Pick an engine and settings for each project from the benchmark, and record it there.
2. Replace Ground Truth's `detectTags`.
3. Replace GompeiVision's `FiducialDetector`, and add the dependencies to its Docker images.
4. Compare GompeiVision before and after on the same recording. Expect the half-pixel shift and nothing else, if the engine and settings stay the same.

## Exit criteria

- [ ] Neither project calls a tag engine directly.
- [ ] Ground Truth's existing tests pass.
- [ ] A Raspberry Pi 5 handles two 1280×800 cameras at 30 fps.
- [ ] GompeiVision has run on a robot with it.
