# GompeiCV Detector

**AprilTag and object detection for FRC cameras, built by FRC Team 190, Gompei and the H.E.R.D.**

> **Status:** design stage. Only the build, tests and CI exist. There's no detection code yet.

GompeiCV Detector will turn an image into detections: AprilTags with exact corners, and objects found by a neural network. It's shared by GompeiField's Ground Truth, which tracks robots from cameras around the field, and GompeiVision, which tracks tags from cameras on the robot.

## What it will do

- **AprilTags with a choice of engine:** UMich AprilTag, OpenCV ArUco and NAPA, with the same results format, corner order and pixel convention from each.
- **Objects with a choice of hardware:** ONNX Runtime for computers with a GPU, and Rockchip's NPU for the Orange Pi 5.
- **A benchmark** that runs every engine on the same pictures, on our own hardware.

It doesn't solve poses, track anything between frames, read cameras or use a network. [Lens](../lens/README.md) has the lens models that turn corners into directions.

## Build and use

It's built with the rest of [GompeiCV](../../README.md#build). To use only this library from another project, add it with `SOURCE_SUBDIR libs/detector` and link `gompeicv::detector` ([how](../../README.md#use-one-from-another-cmake-project)).

## License

[BSD 3-Clause](../../LICENSE). A program that includes the optional NAPA engine has to be distributed under the GPL.
