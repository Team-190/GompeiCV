# Stage 1: tags

> **Status:** not started. Design: [Tags](../TAGS.md).

## Goal

Three tag engines that can be swapped without changing what a result means.

## Tasks

1. **[support]** Pin Eigen, AprilTag and OpenCV in `versions.json`, with a build option for each engine.
2. **[library]** `tags.hpp`: the result, and the `TagDetector` interface.
3. **[support]** Test pictures with known corners, and the [shared tests](../TESTING-AND-CI.md#tests-every-tag-engine-must-pass).
4. **[library]** The AprilTag engine: create and free the detector, convert the image, reorder corners and shift them by half a pixel. Get the shared tests passing before going on.
5. **[library]** The OpenCV engine, starting from Ground Truth's `detect.cpp`.
6. **[support]** Pin NAPA behind `GOMPEICV_DETECTOR_NAPA`, off by default.
7. **[library]** The NAPA engine, through its C interface.
8. **[support]** CI builds with every engine off, and with NAPA on.

## Exit criteria

- [ ] All three engines pass the same tests on Ubuntu, x86-64 and ARM. AprilTag and OpenCV pass on Windows too.
- [ ] The corner order question in [Tags](../TAGS.md#conventions) is answered by a test.
- [ ] With NAPA off, nothing GPL is downloaded or built.
- [ ] A program using only the AprilTag engine doesn't link OpenCV.
