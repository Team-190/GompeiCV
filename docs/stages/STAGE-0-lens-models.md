# Stage 0: lens models

> **Status:** in progress: projection, its Jacobian and undistortion work for both models; the first CI run on GitHub is left. Design: [Lens models](../LENS-MODELS.md).

## Goal

Project points and get the Jacobian for both lens models through one interface, so nothing written later has to know which model it's using.

## Deliverables

- `include/gompeilens/intrinsics.hpp`
- `include/gompeilens/lens.hpp`, `src/lens.cpp`
- `tests/lens_test.cpp`, `tests/projection_test.cpp`, `tests/jacobian_test.cpp`, `tests/unprojection_test.cpp`

## Tasks

1. ✅ **[library]** `intrinsics.hpp`: `OpenCVDistortion` with 14 coefficients, `FisheyeDistortion` with 4, and `Intrinsics` with `fx`, `fy`, `cx`, `cy` and a `std::variant` of the two. Name the coefficients or document their order, since `k3` comes after `p1, p2`.
2. ✅ **[library]** `lens.hpp`: declare projection from intrinsics, a board pose and points to optional pixels, with an optional Jacobian. Write the [column order](../LENS-MODELS.md#jacobian) in the header.
3. ✅ **[library]** `lens.cpp`, projection with the OpenCV model. Work out each point's depth first, and return nothing for points that aren't in front of the camera.
4. ✅ **[library]** Add its Jacobian, moving OpenCV's columns into our order.
5. ✅ **[library]** Test both against known points and numerical derivatives before going on.
6. ✅ **[library]** Add the fisheye model, dropping the skew column, and run the same tests on it.
7. ✅ **[library]** Undistortion for both, projecting back to check that it converged.
8. ✅ **[support]** Add the new files to `CMakeLists.txt`, and add `clang-tidy` and a docs link check to CI.
9. ✅ **[support]** 64-bit ARM Linux in `versions.json`, `cmake/OpenCV.cmake` and CI (the CI jobs haven't run on GitHub yet).

## Tests that must exist

The intrinsics and lens rows in [Testing and CI](../TESTING-AND-CI.md#unit-tests).

## Exit criteria

- [x] Every Jacobian column matches a numerical derivative, for both models.
- [x] Points behind the camera never return a pixel.
- [x] No file except `lens.cpp` checks which model is in use.
- [ ] Tests pass on Ubuntu (x86-64 and ARM) and Windows in CI.
