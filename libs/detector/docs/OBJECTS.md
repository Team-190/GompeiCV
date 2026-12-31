# Objects

> **Status:** design draft, no code yet. Built in [Stage 4](stages/STAGE-4-objects-onnx.md) and [Stage 5](stages/STAGE-5-objects-rknn.md), when a project needs it.

Finds things such as robots and game pieces with a neural network.

## Result

| Field | Meaning |
|---|---|
| `classId` | Which of the model's labels it is |
| `confidence` | 0 to 1 |
| `box` | Left, top, right and bottom, in pixels of the image given, with [the same pixel convention as tags](TAGS.md#conventions) |

A box is roughly where something is. Its corners aren't points on the object, so they can't go into a pose solve. That's why it isn't the same type as a tag ([D2](decisions/D2-tags-and-objects-separate.md)).

## Steps

| Step | Done by |
|---|---|
| 1. Resize to the model's input, keeping the shape and padding the rest | Shared |
| 2. Convert colours and number type | Shared |
| 3. Run the model | Backend |
| 4. Turn the output into boxes | Shared, one decoder per output layout |
| 5. Drop low confidence and overlapping boxes | Shared |
| 6. Move boxes back to the original image | Shared |

PhotonVision does steps 4 and 5 inside its native backend code. Sharing them means one set of tests, and the same model gives nearly the same boxes on every backend ([D6](decisions/D6-shared-object-steps.md)).

Some converted models already do part of step 4 or 5 themselves. The model's description says so, and those steps are skipped.

## Model files

A model is two files: the network in the backend's format, and a JSON description beside it.

| Field | Example |
|---|---|
| Format version | `1` |
| Backend and file | `onnx`, `robots.onnx` |
| Input size, colour order and number type | 640×640, RGB, `uint8` |
| Labels, in order | `["robot"]` |
| Output layout | `yolov8` |
| Overlaps already removed | `false` |
| Licence and source | `AGPL-3.0`, where it came from |

- Loading refuses an unknown format version or layout. A guess would give boxes that are wrong but look fine.
- **The licence is required.** Ultralytics' YOLO models are AGPL, including the ones PhotonVision ships. Whoever adds a model has to have checked.
- Models aren't kept in this repo. The projects ship their own.

## Backends

| Backend | For | Order |
|---|---|---|
| **ONNX Runtime** | Ground Truth's hub: CPU, CUDA, TensorRT, and DirectML on Windows | First, [Stage 4](stages/STAGE-4-objects-onnx.md) |
| **RKNN** | The Orange Pi 5's NPU | Second, [Stage 5](stages/STAGE-5-objects-rknn.md) |
| **Hailo** | A Raspberry Pi 5 with a Hailo board | Only if we buy one |
| **Google Coral** | Older Limelights | Not planned |

ONNX Runtime can't cover the NPUs by itself: its docs list no Hailo support, and its Rockchip page only names the RK1808, not the Orange Pi 5's RK3588.

## Open questions

- Which model families to support first. YOLO is what the FRC tools use, but the licence may rule out Ultralytics' own.
- Whether the RKNN runtime can be shipped with a GPL program such as GompeiVision. Its licence isn't open source.
