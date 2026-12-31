# Integration

> **Status:** design draft. Neither project uses Detector yet. That's [Stage 3](stages/STAGE-3-adoption.md).

## C++

Added with CMake's `FetchContent` ([how](../../../README.md#use-one-from-another-cmake-project)). Turn on the engines you want and link them:

```cmake
set(GOMPEICV_DETECTOR_APRILTAG ON)
FetchContent_MakeAvailable(gompeicv_detector)
target_link_libraries(my_target PRIVATE gompeicv::detector_tags_apriltag)
```

Before 1.0 the API can change in any version, so projects pin a commit.

Detector and Lens don't depend on each other. They agree on the [pixel convention](TAGS.md#conventions), so corners from one go straight into the other.

## GompeiField's Ground Truth

- `detectTags` and `TagDetection` in `tools/groundtruth/core` are replaced. The result type starts from that struct, so little else changes.
- It creates a new OpenCV detector for every image today. It would keep one per camera.
- Detection runs on Raspberry Pi 5 nodes, so the engine has to work on 64-bit ARM.
- **Licence:** GompeiField has no licence file yet. Using NAPA means any program that includes it is distributed under the GPL, so settle that before turning it on.
- Stage 2 there plans robot detection with ONNX, TensorRT, CUDA, DirectML and CPU. That's [Stage 4](stages/STAGE-4-objects-onnx.md) here. Tracking and reading robot numbers stay in Ground Truth.

## GompeiVision

- `FiducialDetector` is replaced. Its settings today are AprilTag with `quad_decimate = 4` and two threads.
- **Corners will move by half a pixel.** It passes AprilTag's corners on without the 0.5 px shift. With a 900 px focal length that's about 3 mm sideways at 5 m, in x and in y. Tell whoever tunes the robot when it changes.
- It passes the image width as the bytes per row, which breaks on images with padding. The [image view](ARCHITECTURE.md#images) keeps the two apart.
- It's already GPLv3, so NAPA is allowed.
- Its Docker images need the new dependencies.
