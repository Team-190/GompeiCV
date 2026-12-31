# GompeiCV Solver architecture

> **Status:** design draft. `gompeicv::solver_core` is built, with the frame conversions, [inputs](#inputs) and [result types](RESULTS.md), and the first solvers in `gompeicv::solver_frame`.

## Goals

- One solving library for GompeiField's Ground Truth and GompeiVision.
- Many solvers with one result type, so they can be swapped and compared.
- Every pose comes with an uncertainty worked out from the measurements, not from a hand-tuned formula.
- Works with every lens model in Lens, fisheye included.
- Light enough to build on a coprocessor: no large solver library.
- Runs on x86-64 (Ubuntu 26.04 and Windows) and 64-bit ARM Linux (Raspberry Pi 5 and Orange Pi 5).

**Not goals:**

| Left out | Where it belongs |
|---|---|
| Finding tags and objects in images | Detector |
| Lens models and intrinsic calibration | Lens |
| Mapping tags, cameras and mounts together | GompeiField's field solve ([D3](decisions/D3-no-gtsam-for-now.md)) |
| Identity, and following objects or other robots over time | The projects |
| Combining solves with odometry | WPILib's pose estimator, in robot code ([D8](decisions/D8-no-robot-filter.md)) |
| Field layout files, team numbers, which tags to trust in a game | The projects |
| NetworkTables, clock sync, cameras | The projects |

## Overview

```
 corners + lens + tag map          heading, floor, height
            │                                │
            └───────────────┬────────────────┘
                            ▼
          closed form ──▶ refinement
          one camera      one camera or all
                            │
                            ▼
                 candidates + covariance
                 + residuals + rejections
```

Closed-form solvers give a starting point. Refinement on real pixels gives the answer and its covariance.

## Targets

| Target | Contains | Needs |
|---|---|---|
| `gompeicv::solver` | Every part below | |
| `gompeicv::solver_core` | Observations, tag maps, results, frame conversions, covariance maths | Eigen, Lens |
| `gompeicv::solver_frame` | Single-frame and multi-camera tag solvers | `solver_core`, OpenCV |
| `gompeicv::solver_objects` | Object position solvers | `solver_core` |

OpenCV types never appear in a public header.

## Conventions

These match what the other repos already do. Getting them wrong gives believable, wrong poses, so [shared tests](TESTING.md#tests-every-tag-solver-must-pass) check each one.

- **Units:** metres, radians, seconds.
- **Transform names say both frames:** `fieldFromRobot * robotFromCamera = fieldFromCamera`. A point in the right-hand frame goes in, the left-hand frame comes out. Same as Ground Truth's `worldFromCamera`.
- **Field, robot and tag frames:** WPILib's. The robot has x forward, y left, z up. A tag's x points out of its face.
- **Camera frame:** OpenCV's, x right, y down, z out of the lens. WPILib's camera frame has x out of the lens, so `core` has one tested conversion, and nothing else converts.
- **Tag corners:** top-left, top-right, bottom-right, bottom-left, seen upright. In the tag's frame, with half size *h*: `(0,-h,h)`, `(0,h,h)`, `(0,h,-h)`, `(0,-h,-h)`.
- **Pixels:** `(0, 0)` is the centre of the top-left pixel, as in Detector and Lens.
- **Covariance:** [its own section](RESULTS.md#covariance), because libraries disagree on its order.

## Inputs

| Type | Holds |
|---|---|
| `TagObservation` | Tag id, four corners in pixels, corner noise in pixels |
| `CameraView` | Capture time, Lens `Intrinsics`, `robotFromCamera` **at that time** and an optional covariance for it, tag observations |
| `TagMap` | Per tag: pose, size, and an optional covariance for how well it's placed |
| `RobotPrior` | Any of: heading, roll and pitch, height, rough pose. Each with a standard deviation |

- **`robotFromCamera` is per view,** so cameras on turrets and other moving mounts work without a special case.
- **Tag size is per tag,** because Ground Truth's upward marks and robot tags needn't match the field's.
- **Unknown priors are absent, not zero or infinite.** Today's code passes `9999999` or infinity to mean "ignore this".
- `TagObservation` is our own small struct, not Detector's, so the two libraries don't depend on each other ([D2](decisions/D2-depends-on-lens-not-detect.md)).

## Threads

- Solvers are functions. They keep no state and can be called from any thread.
- Nothing starts a background thread. The caller decides what's worth one.

## Failures

A solve returns a result or a reason, never a pose of zero. (Limelight documents returning `0,0,0`, which is a real place on the field.)

| Reason | Example |
|---|---|
| Not enough measurements | No known tags in view |
| Not enough information | The measurements leave a direction free, and nothing else fixes it |
| Did not converge | Ran out of iterations, or the step blew up |
| Behind the camera | The only solutions put tags behind the lens |
| Bad input | NaN corners, zero tag size, a heading-based solver with no heading |

**An ambiguous answer isn't a failure.** It's a result with [more than one candidate](RESULTS.md#candidates). Exceptions are for bugs. OpenCV's are caught where we call it.

## Dependencies

| Dependency | Used by | Notes |
|---|---|---|
| Eigen | Everything | Comes with Lens, at the version in `versions.json` |
| Lens | `core` | `Intrinsics`, `project`, `projectWithJacobian`, `unproject` |
| OpenCV | `frame` | Comes with Lens: WPILib's prebuilt 4.10 |
| GoogleTest | Tests | |

Versions are pinned in `versions.json` and nowhere else. Lens is in the same repo, so all three always use the same Eigen and OpenCV. A project that already defines a target keeps its own copy.
