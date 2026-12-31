# Testing and benchmark

> **Status:** the scene generator (`tests/scene.hpp`), the frame conversions, the input types and the closed-form solvers are tested. The rest is the plan, and each stage adds its own tests.

## Principles

1. **Compare with a known answer.** Synthetic scenes come from known poses.
2. **Every solver passes the same tests,** for the situations it supports.
3. **Test the uncertainty, not only the pose.**
4. **Don't let a mistake cancel itself out.** The code that makes test corners must not share its frame conversions with the code that solves them. A few cases are worked out by hand.
5. **Worse accuracy fails CI. Slower doesn't,** because CI machines vary too much.

## CI

The CI jobs, coverage rule, clang-tidy and scripts are shared by all three libraries: [Testing and CI](../../../docs/TESTING-AND-CI.md).

## Tests every tag solver must pass

| Test | Catches |
|---|---|
| Perfect corners give the exact pose | Wrong maths |
| Robot facing 0°, 90°, 180°, 270°, and an odd angle | Mixed-up axes that only show when turned |
| Camera mounted forwards, backwards, sideways, pitched and rolled | Inverted or misordered transforms |
| Corners worked out by hand for one simple scene | The generator and solver sharing a mistake |
| OpenCV and fisheye lenses, with strong distortion | Undistortion skipped, or done twice |
| Noisy corners, many times: the average error is near zero | A steady bias |
| The same: NEES is near the number of unknowns | A covariance that's too confident or too timid |
| One tag seen almost head-on: both candidates come back, and one is right | Lost flips |
| Several tags on one wall | The same, where people don't expect it |
| One tag with a wrong id, among four | Outliers that aren't rejected, or not reported |
| No tags, unknown tags, NaN corners, tags behind the camera | Wrong failure reason, or a pose of zero |

## Other tests

| Part | Tests |
|---|---|
| Frame conversions | Hand-worked cases, and there and back |
| Refinement | Its derivatives against numerical ones. Heading that crosses ±180° |
| Priors | A very tight prior acts as fixed. A very loose one changes nothing |
| Objects | Hand-worked cases. Near the horizon it's refused, or very uncertain |

## Benchmark

A command-line program that runs every solver, and [today's methods](SOLVERS.md#kept-only-for-comparison), on the same corners and writes one table.

| Measure | Notes |
|---|---|
| Position and heading error | Median and 95th percentile, grouped by distance, tag count and viewing angle |
| Flips | How often the first candidate is the wrong one |
| Honesty | NEES |
| Answered | How often it gave a pose. **Always shown with the error,** since any solver looks accurate if it skips the hard frames |
| Time | Median and 95th percentile, on a named board |

| Data | True answer | Good for |
|---|---|---|
| **Synthetic** | Exact | Everything, but only as realistic as its noise |
| **Synthetic with real faults:** moved tags, a mount off by 1°, late heading | Exact | How each solver copes when its assumptions are wrong. This matters more than corner noise |
| **Robot logs** | None | Speed, jumps between frames, and agreement between cameras |
| **Robot logs with Ground Truth running** | Ground Truth's pose | The real test, once GompeiField works. Both use this library, so check Ground Truth against surveyed marks first |

Start from Ground Truth's scene generator, as GompeiDetect plans to.

**Hardware:** Orange Pi 5 for GompeiVision, Raspberry Pi 5 for Ground Truth's nodes, and a desktop for its hub.
