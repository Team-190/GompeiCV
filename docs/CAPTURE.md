# Camera capture

> **Status:** design draft, no code yet. Built in [Stage 3](stages/STAGE-3-capture.md).

Capture finds cameras and gets images from them, for live calibration and for other projects. Calibration doesn't depend on it: saved pictures work the same way.

## What it does

- **List cameras:** name, a stable id, and supported modes (size, frame rate, pixel format).
- **Open** one in a chosen mode. The mode the camera really gave is reported, since drivers may substitute another.
- **Get frames:** the image, its timestamp, and a sequence number that shows dropped frames.
- **Controls:** exposure, gain and focus, where the camera has them, including turning the automatic versions off.
- **Report** when the camera is unplugged, and when it returns.

It's an interface with a backend per platform, plus one that plays back a folder of pictures. That one is what tests and camera-free development use.

## Choosing a mode

- **Calibrate at the size you'll use.** Another size may crop, scale or combine pixels, and the intrinsics don't carry over without knowing which.
- Prefer uncompressed or greyscale over MJPEG, whose compression can shift corners slightly.
- Turn autofocus off. Refocusing changes the intrinsics.
- Use a short exposure and good light, so the board doesn't blur.

## Timestamps

Frames carry the driver's capture time where there is one, otherwise the time of arrival, and say which. Calibration doesn't need exact times. Other projects might, and an arrival time presented as a capture time would mislead them. Ground Truth's triggered cameras have [stricter needs](INTEGRATION.md#gompeifield) that this doesn't try to meet.

## Backends

| Option | For | Against |
|---|---|---|
| **`cv::VideoCapture`** | One API for both. GompeiVision already uses it on Linux | Poor camera listing, no stable ids, and controls and timestamps vary by driver |
| **V4L2 and Media Foundation directly** | Full control of modes, ids, controls and timestamps | Two backends to write and test |
| **WPILib's `cscore`** | Made for FRC cameras, on both platforms | Another large dependency, and it includes streaming servers, which the library shouldn't have |

**Recommendation:** V4L2 and Media Foundation directly. Listing cameras and turning autofocus off reliably are what a calibration app needs most, and `cv::VideoCapture` is weakest there. If the two backends cost too much time, start with `cv::VideoCapture` behind the same interface. That needs OpenCV's `videoio` module, which is in the pinned package but not yet in `cmake/OpenCV.cmake`. Not decided yet.

## Identifying a camera

A calibration belongs to one physical camera and lens. The USB serial number is the best id, but not every camera has one: GompeiVision's ThriftyCams don't, so it matches them by USB port.

So the id says what it's based on: a serial number or a port. When it's only a port, the app warns that swapping cameras would apply the wrong calibration, and suggests labelling the camera.

## Unplugged cameras

Opening, reading and changing a control can all fail at any moment. A lost camera ends the frame stream with a reason instead of hanging. When a camera with the same id returns, it can be opened again, and its settings must be applied again.

## Open questions

- Which backends?
- Which cameras to test with? Proposed: a ThriftyCam and one of Ground Truth's OV9281 cameras.
