# GompeiCV Solver

**Pose solving for FRC cameras, built by FRC Team 190, Gompei and the H.E.R.D.**

> **Status:** early. Three closed-form solvers work on synthetic corners. There's no refinement or uncertainty yet.

GompeiCV Solver will turn detections into poses: where a camera, robot, tag or object is, how sure we are, and why. It's shared by GompeiField's Ground Truth, which tracks robots from cameras around the field, and GompeiVision, which locates the robot from cameras on it.

## What it will do

- **Solve one frame:** every useful PnP method, plus solves that use what the robot already knows, such as its heading and that it's on the floor.
- **Solve many cameras at once,** from every corner they see.
- **Locate objects** on the floor or from several views.
- **Explain every answer:** all candidate poses, a full covariance, the error at each corner, and what was rejected and why.

It doesn't combine solves with odometry (WPILib's pose estimator does), map fields (GompeiField does, with GTSAM), find tags or objects in images, calibrate lenses, follow objects or other robots over time, read cameras or use a network.

## Where it fits

| Library | Turns | Into |
|---|---|---|
| [Detector](../detector/README.md) | An image | Tag corners and object boxes |
| [Lens](../lens/README.md) | Pixels | Directions, and back |
| **Solver** | Corners, boxes, directions | Poses and uncertainty |

## Build and use

It's built with the rest of [GompeiCV](../../README.md#build). To use only this library from another project, add it with `SOURCE_SUBDIR libs/solver` and link `gompeicv::solver` ([how](../../README.md#use-one-from-another-cmake-project)). Lens comes with it.

## License

[BSD 3-Clause](../../LICENSE). PhotonVision's constrained solver is GPL, so ours is written from scratch.
