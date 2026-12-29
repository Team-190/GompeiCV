# GompeiLens architecture

> **Status:** design draft. Only the library's build, tests and CI exist.

## Goals

- One calibration library for GompeiField's Ground Truth, GompeiVision, and our own app.
- Calibration works on saved pictures, with no camera connected.
- The same calibration screen everywhere, whether the camera is on this computer or another one.
- Windows and Ubuntu 26.04 are treated the same. The library runs on x86-64, and on 64-bit ARM under Linux.
- **Not a goal:** where a camera is on the field or robot. That's the job of the projects using the library.

## Overview

```
          Flutter calibration widget
                    │ session connection
     ┌──────────────┼──────────────────┐
  Dart FFI     HTTP/WebSocket     GompeiField hub
     │              │                  │
 C interface   GompeiLens server   Ground Truth tool
     └──────────────┼──────────────────┘
            gompeilens::gompeilens
   session ─▶ detection ─▶ fit ─▶ guidance, model choice
      ▲                     └──▶ lens models
   capture (optional source of images)
```

| Part | What it is | Doc |
|---|---|---|
| Lens models | Projection, Jacobian and undistortion | [Lens models](LENS-MODELS.md) |
| Calibration | Detection, fit, uncertainty, guidance and model choice | [Calibration](CALIBRATION.md) |
| Capture | Finds cameras and gets images from them | [Capture](CAPTURE.md) |
| Session | Runs one guided calibration | [below](#the-calibration-session) |
| C interface | Lets Dart call the library | [Integration](INTEGRATION.md#c-interface) |
| Calibration widget and app | The screen, and a desktop app around it | [Integration](INTEGRATION.md#calibration-widget) |
| Server | Optional separate program | [Integration](INTEGRATION.md#server) |

## The library

Everything in C++ except the server is in one target, `gompeilens::gompeilens`, with no networking code ([D1](decisions/D1-one-library.md)).

Rules that keep it easy to test and embed:

- Public headers use Eigen and standard types. OpenCV is limited to `cv::Mat` for images.
- Detection, fitting, guidance and model choice are functions: the same input gives the same result, with no global state and no clock.
- Calibration never calls capture. Whoever runs the session passes images from one to the other.
- Expected failures, such as no board in the picture, are return values with a reason. Exceptions are for bugs. OpenCV throws, so its exceptions are caught where we call it.

## The calibration session

The session holds the pictures so far and tells the screen what to do next. It's the same object behind all three connections.

| State | Meaning | Goes to |
|---|---|---|
| `collecting` | Waiting for a picture. Has a suggested board pose | `computing`, `finished` |
| `computing` | Refitting and choosing the next pose | `collecting` |
| `finished` | Has a result to save | `collecting`, if more pictures are wanted |

A rejected picture or failed fit returns to `collecting` with the reason, and the previous good result is kept.

**Commands:** add a picture, remove a picture, finish, start over.
**Snapshot:** state, suggested pose, accepted and rejected pictures, current result and √EME. The screen draws only from the snapshot, so a screen that reconnects needs nothing else.

## Threads

- Library functions run on the caller's thread.
- The session has one worker thread for detection and fitting, so the live picture never waits for it.
- Capture has one thread per open camera, and keeps only the newest frame. An old frame is worth nothing to someone holding a board.
- Commands can come from any thread. Changes are announced from the worker thread, and the listener then asks for a snapshot.

## Platform differences

| Piece | Ubuntu 26.04 | Windows |
|---|---|---|
| Compiler | GCC | MSVC |
| OpenCV | WPILib's prebuilt package | The same, with its separate debug build for Debug |
| Processors | x86-64 and 64-bit ARM ([D7](decisions/D7-arm-support.md)) | x86-64 |
| Finding OpenCV at runtime | Build RPATH | DLLs copied next to the program |
| Camera access | V4L2 | Media Foundation (proposed) |
| Desktop app | Flutter for Linux | Flutter for Windows |

NixOS is used for development only. Nothing at runtime depends on it.

## Failure handling

| Failure | What happens |
|---|---|
| No board in a picture | Rejected with a reason, session continues |
| The fit doesn't converge | The last good result stays, and the newest picture is flagged |
| Camera unplugged | Capture reports it. The session keeps its pictures and continues once the camera is back |
| Server connection lost | The session carries on in the server. The screen reconnects and asks for a snapshot |
| App crashes | The session is lost, since it runs in the app. Saving pictures as they're taken makes it recoverable, because calibration runs on saved pictures |

## Dependencies

| Dependency | Used for |
|---|---|
| Eigen | Matrices, and types in the public headers |
| OpenCV (`core`, `calib3d`, later `objdetect`) | Lens models, detection and possibly the fit |
| GoogleTest | Tests only |

Versions are pinned in `versions.json` and nowhere else. A project that already defines `Eigen3::Eigen` or `opencv::calib3d` keeps its own copy. It then has to define every OpenCV target we link, which will include `opencv::objdetect` from Stage 1.

## Decisions

Settled ones are in [decisions/](decisions/README.md).
