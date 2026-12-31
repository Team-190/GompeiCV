# GompeiCV Detector architecture

> **Status:** design draft. Only the build, tests and CI exist.

## Goals

- One detection library for GompeiField's Ground Truth and GompeiVision.
- Changing the engine changes speed and accuracy, never the meaning of a result.
- A project links only the engines it uses.
- Runs on x86-64 (Ubuntu 26.04 and Windows) and 64-bit ARM Linux (Raspberry Pi 5 and Orange Pi 5). An engine may support fewer.

**Not goals:**

| Left out | Where it belongs |
|---|---|
| Poses, lens models, undistortion | Lens, and the projects |
| Tag sizes, allowed ids, field layout | The projects |
| Tracking between frames, reading robot numbers | Ground Truth |
| Camera capture and networking | The projects, and Lens' capture |
| Training models | Outside tools |

## Overview

```
                    image
          ┌───────────┴───────────┐
     TagDetector            ObjectDetector
   ┌──────┼──────┐       resize ─▶ backend ─▶ decode ─▶ remove overlaps
AprilTag OpenCV NAPA               ┌──┴──┐
                              ONNX Runtime RKNN
          │                       │
 id + exact corners      box + class + confidence
```

Tags and objects are separate parts with separate result types ([D2](decisions/D2-tags-and-objects-separate.md)). They share the image type, the build and the benchmark.

## Targets

| Target | Contains | Built |
|---|---|---|
| `gompeicv::detector` | Image view, version | Always |
| `gompeicv::detector_tags` | Tag results and the detector interface | Always |
| `gompeicv::detector_tags_apriltag` | UMich AprilTag engine | `GOMPEICV_DETECTOR_APRILTAG` |
| `gompeicv::detector_tags_opencv` | OpenCV ArUco engine | `GOMPEICV_DETECTOR_OPENCV` |
| `gompeicv::detector_tags_napa` | NAPA engine, GPL | `GOMPEICV_DETECTOR_NAPA`, off by default |
| `gompeicv::detector_objects` | Object results, model descriptions, and the shared steps | Stage 4 |
| `gompeicv::detector_objects_onnx` | ONNX Runtime backend | Stage 4 |
| `gompeicv::detector_objects_rknn` | Rockchip NPU backend | Stage 5 |

Only `gompeicv::detector` exists so far. It never links an engine, so a project only gets the ones it names. Each engine has its own function to create a detector, so nothing in `tags` depends on an engine ([D3](decisions/D3-engines-are-targets.md)). A project that lets the user choose an engine writes the short `switch` itself.

## Images

Detection takes a view of 8-bit pixels: a pointer, width, height, bytes per row, and a format (grey, or BGR for objects). It doesn't own the memory, which has to stay valid during the call.

- **Not `cv::Mat`,** because the AprilTag and NAPA engines don't need OpenCV.
- **Bytes per row are separate from the width,** because a cropped image or a camera buffer can have padding.
- **Images already in GPU memory aren't covered.** Neither project produces them today. If one does, it gets its own overload rather than changing this type.

## Threads

- A detector is an object that's created once and reused, because engines keep buffers and models take long to load.
- One detector handles one image at a time. Use one per camera thread.
- `detect` runs on the caller's thread and returns when it's done. An engine may use more threads inside, set in its settings.

## Failures

| Failure | What happens |
|---|---|
| Nothing found | An empty list. That isn't an error |
| Settings the engine can't use, or a model that won't load | Creating the detector fails with a reason |
| Missing accelerator | Creating the detector fails with a reason. It never falls back to the CPU by itself, because that would only show up as a mysteriously slow camera |
| An engine fails on one image | `detect` returns the reason, so it can't be mistaken for an empty image |

Exceptions are for bugs. An engine's own exceptions are caught where we call it.

## Dependencies

| Dependency | Used by |
|---|---|
| Eigen | Corner types in `tags` |
| AprilTag, OpenCV, NAPA | Their own engine only |
| ONNX Runtime, RKNN runtime | Their own backend only |
| GoogleTest | Tests only |

Versions are pinned in `versions.json` and nowhere else. A project that already defines a target we need, such as `Eigen3::Eigen`, keeps its own copy.
