# Stage 1: calibration from saved pictures

> **Status:** in progress: the corners-only test data, the solver interface, the OpenCV solver, and the covariance and EME are written; our own solver is next. Design: [Calibration](../CALIBRATION.md).

## Goal

Give the library a folder's worth of board pictures and get back intrinsics, how much to trust them, and a file other projects can read.

## Deliverables

- Board description and detection
- The solver interface, with an OpenCV solver and our own
- The fit, for a chosen model, with its covariance and √EME
- The saved calibration format, its schema, and an export for GompeiVision
- Synthetic board pictures for tests, and a first recorded set

## Tasks

1. ✅ **[library]** Corners-only test data: project a board with known intrinsics and add noise. The fit can then be written before detection.
2. ✅ **[library]** The [solver interface](../CALIBRATION.md#the-fit), then the OpenCV solver behind it.
3. ✅ **[library]** The information per picture, the covariance and EME. Check EME against many simulated calibrations.
4. **[library]** Our own solver, using the same information matrices. It can lock any parameter and take a weak prior, which the [splined model](STAGE-6-splined-model.md) needs later. Run the OpenCV solver's tests on it, and compare the two. Its prior on the distortion coefficients keeps the rational models from [breaking down inside the picture](../CALIBRATION.md#expected-mapping-error-eme). Use the same one in the uncertainty.
5. **[library]** The board type and ChArUco detection, with a reason for each rejected picture.
6. **[library]** Reject pictures that fit far worse than the rest, and list them in the result.
7. **[support]** Link `opencv::objdetect` (already defined in `cmake/OpenCV.cmake`), and add a CI project that embeds GompeiLens with its own OpenCV targets.
8. **[support]** The synthetic picture drawing, kept separate from the library's projection code.
9. **[library]** Settle the [saved format](../INTEGRATION.md#saved-calibrations), then write saving, loading and the GompeiVision export, which refuses fisheye.
10. Print and measure a board, and record a first set of pictures with a real camera.

## Tests that must exist

The detection, fit, uncertainty and saved format rows in [Testing and CI](../TESTING-AND-CI.md#unit-tests), and the corners-only and synthetic picture [accuracy tests](../TESTING-AND-CI.md#accuracy-tests).

## Exit criteria

- [ ] Both solvers pass the same accuracy tests, and swapping them changes no other code.
- [ ] Synthetic pictures give a true error within the target, for both models, or the target has been revised with measurements.
- [ ] √EME agrees with the simulated error well enough to rely on, with the measured gap written into the design doc.
- [ ] Two separate picture sets from one real camera agree within their stated uncertainty.
- [ ] GompeiVision runs with an exported calibration.
