# GompeiCV Lens

**Camera capture, lens models and guided intrinsic calibration, built by FRC Team 190, Gompei and the H.E.R.D.**

> **Status:** early. The lens models work: projection, its Jacobian and undistortion, for both models. There's no camera or calibration code yet.

GompeiCV Lens will work out a camera's intrinsics (focal lengths, image centre and lens distortion) from pictures of a ChArUco board. It's shared by GompeiField's Ground Truth, which tracks robots from cameras around the field, and GompeiVision, which tracks tags from cameras on the robot.

## What it will do

- **Both lens models:** OpenCV's (up to 14 distortion coefficients) and fisheye.
- **Guided capture:** after each picture, it picks the board position that should lower the expected error across the image the most.
- **Automatic model choice:** it keeps the simplest distortion model that isn't clearly beaten on pictures left out of the fit.
- **Camera capture,** for calibrating live and for other projects to use.
- **A desktop app** (Flutter, Windows and Linux) that shows where to hold the board and saves the result, plus an optional server for a camera on another machine.

It's one library, `gompeicv::lens`, with no networking code. Calibration runs on saved pictures too, with no camera connected.

## Build and use

It's built with the rest of [GompeiCV](../../README.md#build). To use only this library from another project, add it with `SOURCE_SUBDIR libs/lens` and link `gompeicv::lens` ([how](../../README.md#use-one-from-another-cmake-project)).

## License

[BSD 3-Clause](../../LICENSE).
