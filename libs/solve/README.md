# GompeiSolve

**Pose solving for FRC cameras, built by FRC Team 190, Gompei and the H.E.R.D.**

> **Status:** early. Three closed-form solvers work on synthetic corners. There's no refinement or uncertainty yet. The name is a working one.

GompeiSolve will turn detections into poses: where a camera, robot, tag or object is, how sure we are, and why. It's shared by GompeiField's Ground Truth, which tracks robots from cameras around the field, and GompeiVision, which locates the robot from cameras on it.

## What it will do

- **Solve one frame:** every useful PnP method, plus solves that use what the robot already knows, such as its heading and that it's on the floor.
- **Solve many cameras at once,** from every corner they see.
- **Locate objects** on the floor or from several views.
- **Explain every answer:** all candidate poses, a full covariance, the error at each corner, and what was rejected and why.

It doesn't combine solves with odometry (WPILib's pose estimator does), map fields (GompeiField does, with GTSAM), find tags or objects in images, calibrate lenses, follow objects or other robots over time, read cameras or use a network.

## Where it fits

| Library | Turns | Into |
|---|---|---|
| [GompeiDetect](../detect/README.md) | An image | Tag corners and object boxes |
| [GompeiLens](../lens/README.md) | Pixels | Directions, and back |
| **GompeiSolve** | Corners, boxes, directions | Poses and uncertainty |

## Build and use

It's built with the rest of [GompeiCV](../../README.md#build). To use only this library from another project, add it with `SOURCE_SUBDIR libs/solve` and link `gompeisolve::frame` ([how](../../README.md#use-one-from-another-cmake-project)). GompeiLens comes with it.

## Docs

| Doc | Covers |
|---|---|
| [Architecture](docs/ARCHITECTURE.md) | Scope, targets, conventions, inputs, threads and failures |
| [Solvers](docs/SOLVERS.md) | Every single-frame, multi-camera and object solver, and when to use each |
| [Results](docs/RESULTS.md) | What a solve returns, and how uncertainty is worked out |
| [Integration](docs/INTEGRATION.md) | What GompeiField, GompeiVision and GompeiLib each need to change |
| [Testing and benchmark](docs/TESTING.md) | Tests every solver must pass, and how solvers are compared |
| [Roadmap](docs/ROADMAP.md) | Stages, open questions, and a link to each stage's doc |
| [Solver survey](docs/SOLVER-SURVEY.md) | What PhotonVision, 6328, Limelight, TagSLAM and our own code do, with sources |
| [Decisions](docs/decisions/README.md) | Design decisions (D1–D8) |

## License

[BSD 3-Clause](../../LICENSE). PhotonVision's constrained solver is GPL, so ours is written from scratch ([D6](docs/decisions/D6-no-gpl-code.md)).
