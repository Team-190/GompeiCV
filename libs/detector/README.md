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

## Docs

| Doc | Covers |
|---|---|
| [Architecture](docs/ARCHITECTURE.md) | Scope, the parts, targets, images, threads and failures |
| [Tags](docs/TAGS.md) | Tag results, conventions, the detector interface and each engine |
| [Objects](docs/OBJECTS.md) | Model files, the shared steps around a model, and backends |
| [Benchmark](docs/BENCHMARK.md) | What's measured, on which pictures, and how an engine gets picked |
| [Integration](docs/INTEGRATION.md) | What GompeiField and GompeiVision each need to change |
| [Testing and CI](docs/TESTING-AND-CI.md) | Tests every engine must pass, unit tests and CI |
| [Roadmap](docs/ROADMAP.md) | Stages, open questions, and a link to each stage's doc |
| [Engine survey](docs/ENGINE-SURVEY.md) | What we found out about each engine, and PhotonVision's and Limelight's pipelines, with sources |
| [Decisions](docs/decisions/README.md) | Settled design decisions (D1–D6) |

## License

[BSD 3-Clause](../../LICENSE). A program that includes the optional NAPA engine has to be distributed under the GPL ([D5](docs/decisions/D5-napa-is-optional.md)).
