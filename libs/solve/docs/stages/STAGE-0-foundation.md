# Stage 0: foundation

> **Status:** everything but task 1 is written and passes on Linux. CI hasn't run on it yet. Design: [Architecture](../ARCHITECTURE.md).

## Goal

A repo that builds and tests on every platform, and the types everything uses.

## Tasks

1. **[support]** Get CI passing, now as part of [GompeiCV](../../../../docs/decisions/D1-one-repo.md).
2. **[support]** ✅ Build, presets, lint and coverage scripts, and CI, taken from GompeiDetect. GompeiLens brings Eigen and OpenCV.
3. **[library]** ✅ `frames.hpp`: the conversion between OpenCV's and WPILib's camera frames, and a tag's corners in the field.
4. **[library]** ✅ `observations.hpp` and `tag_map.hpp`: the [inputs](../ARCHITECTURE.md#inputs).
5. **[support]** ✅ Tests for both, with hand-worked cases, and a synthetic scene generator that shares no code with them.

## Exit criteria

- [ ] CI passes on Ubuntu (x86-64 and ARM) and Windows.
- [x] The generator's corners match a scene worked out by hand.
- [x] The library's conversions agree with the generator.
