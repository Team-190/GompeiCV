# Testing and CI

> **Status:** the CI below is written, but hasn't run on GitHub because nothing has been pushed yet. The only test so far checks the version number. The rest is the plan, and each stage adds its own tests.

## Principles

1. **Test on the platforms we ship to:** Ubuntu 26.04 and Windows with native toolchains, not under Nix.
2. **Compare with a known answer.** Synthetic pictures come from known intrinsics, so tests check the true error and not only how well the fit matched.
3. **No hardware needed to merge.** Capture is tested with a playback camera. Real cameras are a manual check.
4. **Worse numbers are failures.** Accuracy has thresholds.

## CI today

`.github/workflows/ci.yml` runs on every PR and on pushes to `main`:

| Job | Runs |
|---|---|
| `lint` | `clang-format`, `gersemi` (CMake format) and `actionlint` |
| `linux` | Build and test on x86-64 and 64-bit ARM ([D7](decisions/D7-arm-support.md)): debug, release, and debug with AddressSanitizer and UBSan |
| `windows` | Build and test with MSVC: debug and release |

Compiler warnings are errors in every preset. Tool and dependency versions come from `versions.json`.

## CI to add

| Job | When | What |
|---|---|---|
| Link check | Now | Relative links in the docs |
| `clang-tidy` | Stage 0 | There's already a `.clang-tidy`, but CI doesn't run it |
| Embedding | Stage 1 | A small project that adds GompeiLens with its own Eigen and OpenCV targets |
| Flutter | Stage 4 | `dart format`, `flutter analyze`, `flutter test`, and app builds on both platforms, plus the web build in Stage 5 |
| Packages | Stage 4 | Install and start the app on clean machines |
| Accuracy, long version | Stage 2 | Nightly, with many more simulated cameras than a PR runs |

## Unit tests

| Component | Tests |
|---|---|
| Intrinsics | Defaults, and that each model has the right number of coefficients |
| Lens: projection | Both models against hand-worked points and against OpenCV; the image centre; a point on the axis; points behind and exactly beside the camera return nothing |
| Lens: Jacobian | Every column against a numerical derivative, for both models, with every coefficient non-zero |
| Lens: undistortion | Pixel → ray → pixel comes back, including near the corners; a pixel that can't converge is reported |
| Detection | Generated boards: full, partly covered, legacy pattern, wrong board, blank image |
| Fit | The same tests for both solvers, which must also agree with each other. Recovers known intrinsics without noise, then within limits with noise; both models; too few or all face-on pictures are reported, not returned as good |
| Uncertainty | EME against the average true error of many simulated calibrations; more pictures never raise it, at fixed noise and intrinsics |
| Guidance | Skips poses that are behind the camera, outside the image or folded back; gives the same answer every time; beats random poses on average |
| Model choice | Picks the simple model for simple data and the bigger one when it's needed; picks fisheye for fisheye data |
| Session | Every state change; a rejected picture keeps the last result; removing a picture; commands from several threads |
| Capture | With playback: listing, dropped frames, unplugging and returning, and refused modes |
| Saved format | Save and load gives the same values; unknown versions and models are refused; matches its schema |
| C interface | Called from a C test: errors, freed handles, null arguments, and exceptions that don't escape |
| Widget | Flutter tests with a fake connection, for every session state |
| Server | Every message; refused `Host` and `Origin`; size limits; local-only by default; refuses other addresses without a password |

## Accuracy tests

**Corners only, on every PR.** Project a board's corners with known intrinsics, add noise, and calibrate. It's quick enough to run many cameras and doesn't depend on detection.

**Synthetic pictures, on every PR.** Draw the board as the camera would see it, distortion included, with blur and noise. These cover detection and catch half-pixel mistakes, so the drawing code must follow the [pixel convention](LENS-MODELS.md#conventions). It must not share its projection code with the library, or the same mistake would cancel out.

**Recorded pictures, nightly.** Sets from real cameras. There's no true answer, so check that two separate sets from one camera agree, and that results don't change unexpectedly.

The thresholds are the targets in [Calibration](CALIBRATION.md#goals), once measured. Random tests use fixed seeds. Picture sets over 1 MB go in Git LFS.

## Integration tests

- Saved pictures → calibration → saved file → loaded and used to project (Stage 1).
- A whole guided session with a simulated camera that holds the board where it's told, with some error (Stage 2).
- The same session through playback capture (Stage 3), the C interface from Dart (Stage 4) and the server (Stage 5), each giving the same result as C++.

## Manual hardware checks

Before a release, on Windows and Ubuntu: calibrate a real camera with the app, unplug it part way through, and compare two calibrations of the same camera.

## Merge rules

- `lint`, `linux` and `windows` must pass.
- New library code comes with the tests in its row above.
- A flaky test is fixed or removed from the required set with an issue. It's never silently retried.

## Open questions

- GompeiField requires every line and branch to be run by a test. Should GompeiLens?
