# D4: One corner order and pixel convention

**Status:** accepted, 2026-12-31

## Decision

Tag corners are top-left, top-right, bottom-right, bottom-left on the upright tag. Whole-number pixels are pixel centres. Each engine's code converts to this, and shared tests check it.

## Why

- Ground Truth and GompeiVision already use this order.
- OpenCV and GompeiLens already use these pixels, so corners go into them unchanged.
- The engines differ, and the mistakes are quiet: half a pixel is a small steady error, and a half turn is a believable pose that's upside down.

## Not chosen

- **Returning each engine's own convention:** every project would need to know which engine it has.

## Consequences

- GompeiVision's corners move by half a pixel when it switches.
- A new engine isn't finished until it passes the [shared tests](../TESTING-AND-CI.md#tests-every-tag-engine-must-pass).
