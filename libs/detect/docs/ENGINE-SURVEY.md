# Engine survey

> Looked up on 2026-12-31, and kept as a record. **We haven't run any of these.** Speeds and accuracies are what others reported. [Benchmark](BENCHMARK.md) is where our own go.

## Tag engines

### UMich AprilTag

[Repo](https://github.com/AprilRobotics/apriltag), [header](https://github.com/AprilRobotics/apriltag/blob/master/apriltag.h)

- C, BSD 2-Clause, no outside dependencies. Its README only claims official support for Linux.
- Returns the id, corrected bits, a decision margin, a homography, the centre and four corners.
- Main settings: `nthreads`, `quad_decimate` (faster, but a shorter range), `quad_sigma`, `refine_edges` and `decode_sharpening`.
- A tag family object should be given to only one detector.
- Its docs don't say where pixels are counted from. NAPA's docs put AprilTag's corner values 0.5 px above pixel-centre ones on both axes, which agrees with what Ground Truth corrects for in OpenCV's AprilTag mode.

### OpenCV ArUco

Read from the headers of the OpenCV 4.10 that GompeiField pins.

- Corner refinement is one of `NONE` (the default), `SUBPIX`, `CONTOUR` or `APRILTAG`. The last also finds tags the AprilTag 2 way. Ground Truth uses it.
- `useAruco3Detection` turns on a faster search, off by default.
- One [vendor test](https://www.chiefdelphi.com/t/helios-2027-0-0-beta-1-on-raze-atlas-multi-camera-pose-and-apriltag-benchmarks/527118) had it slower than AprilTag, at 81 ms against 45 ms. We don't know which settings it used.

### NAPA

[Repo](https://github.com/zwatx/NAPA), [announcement and discussion](https://www.chiefdelphi.com/t/introducing-napa-a-faster-apriltag-detector/525801)

- A C library with CMake support and Python bindings, by Zachary Wilson. GPL-3.0-only, with a commercial licence on request.
- Runs on the CPU. Prebuilt for x86-64 and ARM64 Linux, Windows, macOS and Android.
- Looks at a sparse grid of pixels and only studies likely tags closely, instead of processing every pixel.
- `min_tag_px` sets the smallest tag it's sure to touch, 22 by default. Smaller costs more time.
- `fit_tag_edges`, off by default, gives better corners for about 0.1 to 0.2 ms per tag on a Raspberry Pi 5.
- **Speed:** the author reports 25 times faster than WPILib's default AprilTag settings on one laptop core. Others also found it many times faster, on a Raspberry Pi 5 module and a Jetson's CPU.
- **On match footage:** Spectrum replayed 54,000 frames. NAPA's default (then 32 px) saw fewer tags than AprilTag at decimate 2 (34,625 against 38,916). Set to 16 px it saw more (44,954) and was still about seven times faster.
- **Weak spots reported:** motion blur longer than about 1/8 of the tag, overexposed frames, and small tags at default settings.
- **Not known:** corner accuracy on real footage. Every corner error we found is from drawn pictures, mostly the author's own.
- First announced in November 2026. Version 1.0 came out around 20 December, and 1.1 a few days later.

### ArUco Nano

[Version 10 header](https://master.dl.sourceforge.net/project/aruco/ArucoNano-v10/aruco_nano.h), [project page](https://www.uco.es/investiga/grupos/ava/portfolio/aruco/)

- One header, needs OpenCV. The header has an MIT-style licence, unlike the main ArUco library's GPLv3.
- Supports AprilTag 36h11 since version 5.
- Refines corners with `cv::cornerSubPix`.
- We found no speed figures.

### ArUco Max

[Source, in 3061's fork of Northstar](https://github.com/HuskieRobotics/Northstar/tree/main/aruco_max_cpp)

- 6328's version of ArUco Nano, with the threshold step on Apple's Metal. MIT-style licence. 6328 doesn't support other teams using it.
- The build is set up for macOS, and only Python can call it.
- [3061 measured](https://github.com/HuskieRobotics/Northstar/issues/27) its corners 0.44 to 0.56 px too far inwards, and blamed `cornerSubPix`. Fitting lines to the tag's edges instead fixed most of it.

### CUDA detectors

FRC 971's detector and versions of it run on Jetsons. In the NAPA thread, Spectrum found NAPA's typical corner error about the same as the CUDA detector's. We didn't manage to read its source, so its licence and requirements aren't checked.

## Object detection in FRC tools

### PhotonVision

[Docs](https://docs.photonvision.org/en/latest/docs/objectDetection/about-object-detection.html), [detector interface](https://github.com/PhotonVision/photonvision/blob/main/photon-core/src/main/java/org/photonvision/vision/objects/ObjectDetector.java)

- Runs on two NPUs: the Orange Pi 5 with RKNN, and the Rubik Pi 3 with TensorFlow Lite.
- Takes 8-bit Ultralytics YOLO models at 640×640: v8 and v11 on both, and v5 on the Orange Pi.
- One interface with a class per backend, and a stand-in that finds nothing when there's no model.
- A model's description has its labels, size, backend and YOLO version.
- Resizing is shared Java code. On the Rubik Pi, decoding and overlap removal are in the native backend. The Orange Pi's is also a native call, which we didn't read.
- AprilTags and objects are separate pipeline types.
- Code is GPL. The models it ships are AGPL.

### Limelight

[Neural network docs](https://docs.limelightvision.io/docs/docs-limelight/pipeline-neural/getting-started-with-neural-networks), [Limelight 4](https://docs.limelightvision.io/docs/docs-limelight/getting-started/limelight-4), [results format](https://docs.limelightvision.io/docs/docs-limelight/apis/json-results-specification)

- Uses a Google Coral on older models, and the CPU or an optional Hailo-8 on the Limelight 4.
- Quotes about 20 fps for MobileNet SSD on the Limelight 4's CPU, and 80 fps for YOLOv8 on the Hailo-8.
- The user uploads a model (`.tflite` or `.hef`) and a list of labels.
- Returns the class, confidence, angles from the crosshair, area, and optionally the corners.

## Runtimes

| Runtime | Runs on | Licence | Notes |
|---|---|---|---|
| [ONNX Runtime](https://onnxruntime.ai/docs/execution-providers/) | CPU, CUDA, TensorRT, DirectML, Qualcomm, Intel and more | Not checked | No Hailo. Its [Rockchip page](https://onnxruntime.ai/docs/execution-providers/community-maintained/RKNPU-ExecutionProvider.html) is a preview that only lists the RK1808 |
| [RKNN](https://github.com/airockchip/rknn-toolkit2) | Rockchip NPUs, RK3588 included | [Its own](https://github.com/airockchip/rknn-toolkit2/blob/master/LICENSE), not open source | C interface. We didn't find a clear permission to ship the runtime |
| [HailoRT](https://github.com/hailo-ai/hailort) | Hailo accelerators | MIT | C and C++. The Hailo-8 needs the `hailo8` branch |
