# Integration

> **Status:** design draft. None of these interfaces exist yet. Names and messages are proposals until the stage that builds them.

How other code uses GompeiLens: from C++, from Dart, over a network, or by reading a saved calibration.

## C++

Add the library with `FetchContent`, as shown in the [README](../../../README.md#use-one-from-another-cmake-project). There are three levels, and a project uses the lowest one that does the job:

| Level | For |
|---|---|
| Lens models | Projecting and undistorting with an existing calibration |
| Calibration functions | Calibrating from pictures or corners you already have |
| Session | Guided calibration with your own screen |

Before 1.0 the C++ API can change in any version, so projects pin a commit.

## Saved calibrations

A saved calibration needs: a format version, the camera id and what it's based on, the image size, the lens model **by name**, `fx`, `fy`, `cx`, `cy`, the distortion coefficients, RMS error, √EME, the covariance, the board used, the date and the GompeiLens version.

| Option | For | Against |
|---|---|---|
| **JSON** | Readable from C++, Dart, Python and Java, and easy to validate | Needs a JSON library in C++ |
| **OpenCV's YAML** (`cv::FileStorage`) | No new dependency, familiar | Awkward outside OpenCV |
| **WPILib or PhotonVision's format** | Works with existing tools | May not hold both models or the uncertainty. Not researched yet |

**Recommendation:** JSON with a schema in the repo, plus exports for other formats where there's a need. Not decided yet.

```json
{
  "format": 1,
  "camera": { "id": "…", "id_from": "serial" },
  "image_size": [1280, 800],
  "model": "opencv",
  "focal": [901.2, 900.8],
  "centre": [641.3, 398.7],
  "distortion": [0.05, -0.11, 0, 0, 0.02, 0, 0, 0, 0, 0, 0, 0, 0, 0],
  "rms_px": 0.21,
  "expected_error_px": 0.12
}
```

The values are made up, and the example leaves out some of the fields above. A reader must refuse an unknown `format` or `model`, not guess.

## C interface

Dart can't call C++ directly, so the library has a small C interface over the session and capture ([D3](decisions/D3-app-uses-ffi.md)):

- Sessions and cameras are opaque handles with create and destroy functions.
- Every call returns a status code. The error text is a separate call. No C++ exception may cross into Dart.
- Whoever allocates memory frees it, and the header says which for each function.
- Snapshots cross as JSON, matching the server's messages, so Dart has one parser. Images cross as pointers with a size, row length and pixel format.
- Change notifications can come from any thread. On the Dart side that means `NativeCallable.listener`, which runs later on Dart's own thread, so a notification carries no pointers and only says "ask for a snapshot".

## Calibration widget

A Flutter package with the calibration screen. It takes a connection, an abstract class with the session's commands, its snapshots and the live picture:

| Used in | The session runs in | Connection |
|---|---|---|
| Desktop app | the app itself | C interface, through Dart FFI |
| Desktop app or browser, camera elsewhere | the GompeiLens server | HTTP and WebSocket |
| GompeiField's dashboard | the Ground Truth tool | the GompeiField hub |

FFI doesn't exist in a browser, so the package must not import it from the shared part, or the web build breaks.

## Server

An optional, separate program for a camera on another machine, or calibrating from a browser ([D4](decisions/D4-separate-local-server.md)). It's the only part with an HTTP library. Proposed: cpp-httplib, which GompeiField's hub uses.

| Message | Use |
|---|---|
| `GET /api/v1/cameras` | List cameras |
| `POST /api/v1/sessions` | Start a session with a camera, mode and board |
| `GET /api/v1/sessions/{id}` | Snapshot |
| `POST /api/v1/sessions/{id}/pictures` | Take a picture now, or upload one |
| `DELETE /api/v1/sessions/{id}/pictures/{n}` | Remove a picture |
| `POST /api/v1/sessions/{id}/finish` | Finish |
| `GET /api/v1/sessions/{id}/result` | The saved calibration |
| `DELETE /api/v1/sessions/{id}` | End the session and release the camera |
| `WS /api/v1/sessions/{id}/live` | Snapshots as they change, and preview images |

The preview can be small and compressed. Pictures used for calibration are taken at full size on the server and never go through the preview.

### Safety

- It listens on `127.0.0.1` unless told otherwise.
- That alone doesn't stop a web page open on the same computer from calling it. So it also checks the `Host` and `Origin` headers, WebSocket connections included.
- Listening on other addresses exposes a camera to the network. Proposed: require a password for that, and refuse to start without one.
- Uploads have a size limit, and session ids can't be used as file paths.

## GompeiField

Ground Truth plans a `calibrate-intrinsics` action, with results stored by camera serial number. GompeiLens would do that work. What has to change there:

- Its `Intrinsics` struct holds only `fx`, `fy`, `cx` and `cy`, and `camera.cpp` projects and unprojects with no distortion. Both would move to GompeiLens' lens model.
- The two repos pin OpenCV separately. GompeiLens uses GompeiField's targets when they exist, so the versions must stay compatible.
- Each ceiling camera is attached to a Raspberry Pi 5 node, and the hub does the calibration. So pictures or corners come from Ground Truth's own node software, not from GompeiLens' capture. GompeiLens can run on the node too ([D7](decisions/D7-arm-support.md)), for example to undistort there.
- **Conflict to settle:** the hub's dashboard is designed so that "tools ship no UI code", with panels declared in manifests. The calibration widget would be a built-in part of the dashboard, which needs a decision record in GompeiField.

## GompeiVision

It reads `camera_matrix` (9 numbers) and `distortion_coefficients` (any length) from NetworkTables, and passes them to OpenCV's standard functions.

- **OpenCV model:** works now. An export writes the matrix row by row and the coefficients in OpenCV's order.
- **Fisheye: doesn't work, and fails silently.** Nothing says which model the numbers belong to, so four fisheye coefficients would be read as k1, k2, p1, p2. GompeiVision needs a model name next to them, and fisheye versions of its undistortion and pose steps. Until then the export must refuse a fisheye calibration.
- **Splined ([Stage 6](stages/STAGE-6-splined-model.md)):** OpenCV has no such model, so the export must refuse it. GompeiVision could use one only through GompeiLens' own `unproject`. Otherwise, fit an OpenCV model to the same corners and export that.
- An empty coefficient list is ignored rather than clearing the old one, so an export always writes the full list, zeros included.

## Open questions

- The saved format, and which exports are worth having.
- Whether the GompeiField dashboard includes the widget.
