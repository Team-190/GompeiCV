# Results

> **Status:** the types are written, in `result.hpp`. No solver fills them in yet: that's [Stage 1](stages/STAGE-1-single-frame.md).

Every tag solver returns the same type. Rich results are the reason to have this library: today robot code gets a pose and guesses how good it is from the distance.

## Candidates

A list, best first. Usually one. Two when the pose can flip.

| Field | Meaning |
|---|---|
| `fieldFromRobot`, `fieldFromCamera` | The pose |
| `covariance` | 6×6, see below |
| `covarianceTrusted` | Whether the covariance means anything here, see [below](#when-it-cant-be-trusted) |
| `cost` | What was minimised: squared errors in standard deviations, after the robust loss |
| `rmsPixels` | Typical corner error, in pixels |
| `tags`, `weakDirections`, `start`, `iterations`, `converged` | [Diagnostics](#diagnostics) that differ between candidates |

`ambiguity` is the best candidate's `rmsPixels` divided by the second's: near 0 is clear, near 1 is a coin flip. It's PhotonVision's definition, so thresholds carry over roughly. It's absent when there's one candidate.

## Covariance

**Order:** x, y, z, roll, pitch, yaw, in metres and radians, the same as Ground Truth's `robots/<team>/covariance`.
**Meaning:** position error along the field's axes, then a small rotation about the field's axes.

> **GTSAM is different on both counts.** Its `Pose3` puts rotation first, and measures errors in the body's own axes. GompeiField's field solve uses GTSAM and converts there. Skipping that gives numbers that look fine whenever the robot faces 0°.

**Where it comes from:** at the solution, each measurement says how much it would complain about a small move. Added up, that's the information matrix. Its inverse is the covariance:

```
Σ = (Jᵀ W J)⁻¹      J: how pixels and priors change with the pose
                     W: 1 / noise², reduced by the robust loss
```

So distance, tag size, tag count, viewing angle, camera resolution and spread across the image are all counted, with no formula to tune.

**What has to go in for that to be true:**

| Error | How it's included |
|---|---|
| Corner noise | Per corner. GompeiDetect's benchmark measures it for each engine |
| Tag placement | The `TagMap` covariance. It moves all four corners together, so it isn't treated as four separate errors |
| Camera mount | Optional covariance on `robotFromCamera` |
| Lens calibration | GompeiLens' covariance. Later, if the benchmark shows it matters |

**What it can't tell you:**

- **Flips.** Each candidate's covariance only covers its own neighbourhood. Look at the list.
- **Steady errors.** A tag that's 3 cm off is still 3 cm off after 100 frames. Treating frames as independent makes a pose estimator too confident, so GompeiVision applies a [minimum uncertainty](INTEGRATION.md#gompeivision). Mapping the field fixes the cause.
- **Wrong assumptions.** A floor solve on a tipping robot is confidently wrong.

A solve with fixed directions (such as the floor's z) gives them zero variance and lists them as fixed, so nobody mistakes them for measurements.

`toStdDevs2d()` gives x, y and heading standard deviations for WPILib's pose estimator, which only takes those three.

### When it can't be trusted

A covariance assumes that the cost is shaped like a bowl around the answer. With one tag that's far away or head-on, it isn't: tilting the tag either way looks almost the same. The claimed error is then far too small, and no solver can fix that from the corners alone.

From an experiment on 2026-12-31, with one camera (f = 900 px), 0.165 m tags and 0.3 px of corner noise. It started from the closed form, refined, and took the candidate nearest the truth. An honest NEES is 6:

| Case | NEES |
|---|---|
| 4 tags, 1 to 6 m | 5.7 to 6.4 |
| 2 tags, 1 to 4 m | 5.8 to 6.6 |
| 1 tag turned 45°, at 1, 3 and 6 m | 6.1, 6.6, 12 |
| 1 tag turned 20°, at 2, 3 and 6 m | 6.1, 9.1, 49 |
| 1 tag head-on, at 1, 2 and 6 m | 7.4, 25, 165 |

`covarianceTrusted` will be false in the bad cases. A heading prior ([Stage 2](stages/STAGE-2-constraints.md)) should fix many of them, because it settles the tilt.

## Diagnostics

| Field | Answers |
|---|---|
| `tags` | For each tag used: how far off each corner is and in which direction, its weight, its own RMS error, distance, viewing angle and size in pixels |
| `rejections` | What was thrown out: not in the map, bad corner, behind the camera, outlier, failed a check |
| `priorPull` (Stage 2) | How far the answer moved from each prior, in standard deviations. A large heading pull means a bad gyro angle, or a bad mount |
| `weakDirections` | Directions the measurements barely fix, and how barely. For example "z and pitch, together" |
| `fixed` (Stage 2) | Directions that were assumed and not solved |
| `coplanar` | Whether all the points were on one plane, so a flip was possible |
| `start`, `iterations`, `converged`, `duration` | What ran, and how it went |

The diagnostics are plain data. Each project decides what to log or publish. They cost little next to the solve, but the parts that allocate memory can be turned off.

## Is the covariance honest?

For each solve on data with a true answer, compare the real error to the claimed covariance (the normalised error squared, or NEES). For a 3-number pose it should average 3. Much higher means overconfident, much lower means timid. This is a [test](TESTING.md#tests-every-tag-solver-must-pass), not only a benchmark number.
