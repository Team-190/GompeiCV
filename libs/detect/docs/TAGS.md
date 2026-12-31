# Tags

> **Status:** design draft, no code yet. Built in [Stage 1](stages/STAGE-1-tags.md). Where each engine's facts come from is in the [engine survey](ENGINE-SURVEY.md).

## Result

| Field | Meaning |
|---|---|
| `id` | The tag's number in its family |
| `family` | 36h11 is the only one we need. It's in the result so adding one later doesn't change the type |
| `corners` | Four corners in pixels, in the order below |
| `correctedBits` | How many bits were wrong and got corrected, if the engine says |
| `margin` | The engine's own confidence, if it has one |

`margin` can't be compared between engines, so a threshold on it belongs to one engine's settings.

## Conventions

Every engine must return these, and [shared tests](TESTING-AND-CI.md#tests-every-tag-engine-must-pass) check it ([D4](decisions/D4-corner-convention.md)).

- **Corner order:** top-left, top-right, bottom-right, bottom-left, as seen when the tag is upright. The order belongs to the tag, so it turns with it.
- **Pixels:** whole numbers are pixel centres, and `(0, 0)` is the centre of the top-left pixel. That's the same as OpenCV and GompeiLens.
- **Distortion:** corners are where they are in the image given. Nothing is undistorted.

What each engine needs:

| Engine | Corner order | Pixels |
|---|---|---|
| UMich AprilTag | Reorder. GompeiVision treats its corners as bottom-left, bottom-right, top-right, top-left | Subtract 0.5 from x and y |
| OpenCV ArUco | To check | Subtract 0.5 with `CORNER_REFINE_APRILTAG`, as Ground Truth does. Check the other modes |
| NAPA | To check | Already pixel centres |

> **Check the order with a test, not by reading docs.** NAPA documents its order as AprilTag's corners 1, 0, 3, 2 and says that matches OpenCV. GompeiVision takes AprilTag's corner 3 as top-left. Those start on opposite corners, so either one of them is wrong or the engines define "upright" half a turn apart. A half-turn mistake gives a believable pose that's upside down.

## The detector

`TagDetector` has one job: an image in, a list of tags or a reason out. Each engine has its own settings struct and its own function that creates a detector.

Settings aren't shared, because the same word means different things. AprilTag's `quad_decimate` shrinks the image, while NAPA's `min_tag_px` sets the smallest tag its search is sure to touch.

## Engines

| Engine | Why it's here | Licence |
|---|---|---|
| UMich AprilTag | The baseline, and what GompeiVision uses now | BSD 2-Clause |
| OpenCV ArUco | What Ground Truth uses now | Apache 2.0 |
| NAPA | Reported to be many times faster on the boards we use | GPL-3.0, so optional ([D5](decisions/D5-napa-is-optional.md)) |

**Not planned:**

- **ArUco Nano:** one MIT header, so cheap to add. It sharpens corners with OpenCV's `cornerSubPix`, which 3061 measured pulling corners inwards in the closely related ArUco Max. Worth adding only if the other three fall short.
- **ArUco Max:** built for Macs, with Python bindings only.
- **CUDA detectors:** need an NVIDIA GPU, which neither the Orange Pi 5 nor the Raspberry Pi 5 has.

A new engine has to pass the shared tests and beat the current ones [on hardware we use](BENCHMARK.md#picking-an-engine).

## Corner accuracy

Pose uncertainty depends on how noisy the corners are, and that differs between engines. The benchmark measures it for each engine, and the projects can use the number in their pose solve. A steady pull in one direction matters more than noise, because averaging frames doesn't remove it: corners pulled 0.5 px inwards on every side of a 50 px tag make it look 2% further away.
