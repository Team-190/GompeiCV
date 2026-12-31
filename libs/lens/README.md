# GompeiLens

**Camera capture, lens models and guided intrinsic calibration, built by FRC Team 190, Gompei and the H.E.R.D.**

> **Status:** early. The lens models work: projection, its Jacobian and undistortion, for both models. There's no camera or calibration code yet.

GompeiLens will work out a camera's intrinsics (focal lengths, image centre and lens distortion) from pictures of a ChArUco board. It's shared by GompeiField's Ground Truth, which tracks robots from cameras around the field, and GompeiVision, which tracks tags from cameras on the robot.

## What it will do

- **Both lens models:** OpenCV's (up to 14 distortion coefficients) and fisheye.
- **Guided capture:** after each picture, it picks the board position that should lower the expected error across the image the most.
- **Automatic model choice:** it keeps the simplest distortion model that isn't clearly beaten on pictures left out of the fit.
- **Camera capture,** for calibrating live and for other projects to use.
- **A desktop app** (Flutter, Windows and Linux) that shows where to hold the board and saves the result, plus an optional server for a camera on another machine.

It's one library, `gompeilens::gompeilens`, with no networking code. Calibration runs on saved pictures too, with no camera connected. The [roadmap](docs/ROADMAP.md) has the order things get built in.

## Build and use

It's built with the rest of [GompeiCV](../../README.md#build). To use only this library from another project, add it with `SOURCE_SUBDIR libs/lens` and link `gompeilens::gompeilens` ([how](../../README.md#use-one-from-another-cmake-project)).

## Docs

| Doc | Covers |
|---|---|
| [Architecture](docs/ARCHITECTURE.md) | How the parts fit together, the calibration session, threads, platforms and failures |
| [Lens models](docs/LENS-MODELS.md) | Both models, pixel convention, projection and Jacobian |
| [Calibration](docs/CALIBRATION.md) | Board detection, the fit, uncertainty, guided capture and model choice |
| [Camera capture](docs/CAPTURE.md) | Camera interface, backends and camera ids |
| [Integration](docs/INTEGRATION.md) | C++, C and server interfaces, saved calibrations, GompeiField and GompeiVision |
| [Testing and CI](docs/TESTING-AND-CI.md) | Tests for each part, accuracy checks and CI |
| [Roadmap](docs/ROADMAP.md) | Stages, open questions, and a link to each stage's doc |
| [Decisions](docs/decisions/README.md) | Settled design decisions (D1–D8) |
| [Design plan](docs/DESIGN-PLAN.md) | The plan these docs were written from |

## License

[BSD 3-Clause](../../LICENSE).
