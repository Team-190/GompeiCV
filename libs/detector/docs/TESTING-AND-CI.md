# Testing and CI

> **Status:** only the version number is tested. The rest is the plan, and each stage adds its own tests.

## Principles

1. **Every engine passes the same tests.** That's what makes them interchangeable.
2. **Compare with a known answer.** Synthetic pictures come from known corners.
3. **No special hardware needed to merge.** Accelerators are a manual check.
4. **Worse numbers are failures.** Accuracy has thresholds. Speed doesn't, because CI machines vary too much.

## CI

The CI jobs, coverage rule, clang-tidy and scripts are shared by all three libraries: [Testing and CI](../../../docs/TESTING-AND-CI.md).

**To add in Stage 1:** a build with every engine off, since that's what proves the engines are optional, and one with NAPA on.

Accelerator backends can't run in CI. Keep them thin, so that little has to be left out of coverage.

## Tests every tag engine must pass

One set of tests, run once per engine that was built:

| Test | Catches |
|---|---|
| An upright tag gives the corners in order | Wrong order |
| The same tag turned by 90°, 180° and 270° | An order fixed to the image rather than the tag |
| Known corners at fractions of a pixel, averaged over many | A half-pixel shift |
| Average corner movement towards the centre stays under a limit | Corners pulled inwards |
| Several tags, a tag cut off by the edge, a blank image | |
| An image with padding at the end of each row gives the same result as one without | Mixing up width and bytes per row |
| The same detector used on images of different sizes | Stale buffers |
| Unusable settings fail with a reason | |

The code that draws the pictures must not use an engine's own tag drawing for the expected corners, or the same mistake would cancel out.

## Unit tests

| Component | Tests |
|---|---|
| Image view | Sizes, padding, and refusing impossible values |
| Benchmark scoring | Hand-worked cases: missed, wrong, repeated and swapped tags |
| Resizing for a model | Wide and tall images; a box sent there and back returns to the same place |
| Output decoders | Recorded outputs with known boxes, for each layout and number type |
| Overlap removal | Same and different classes, equal confidence, no boxes |
| Model description | Matches its schema; unknown versions and layouts are refused |
| Object backends | A tiny model with a known output, on the CPU in CI |

## Manual hardware checks

Before a project takes a new version: the benchmark on a Raspberry Pi 5 and an Orange Pi 5, compared with the last one. From Stage 5, the same model on the NPU and on ONNX Runtime's CPU.
