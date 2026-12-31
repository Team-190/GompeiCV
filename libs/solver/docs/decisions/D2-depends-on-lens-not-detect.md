# D2: Depends on Lens, not on Detector

**Status:** proposed, 2026-12-31

## Decision

Solver uses the lens models in Lens directly. It has its own small type for a detected tag, and doesn't depend on Detector.

## Why

- Refinement needs the lens' derivatives, and Lens has them, tested, for every model.
- A detected tag is an id and four corners. Sharing that type isn't worth tying two repos' versions together.
- Corners can come from elsewhere: a log, a simulator, or a Limelight.

## Not chosen

- **Taking already undistorted directions:** no lens dependency, but noise is in pixels, and it can't be weighted properly after undistortion.
- **A shared types repo:** a fourth repo for one struct.

## Consequences

- Projects copy tags from one struct to the other.
- Both libraries must keep the same corner order and pixel convention, and both test it.
- Lens' `project` functions return new vectors on each call. If that shows up in timing, ask for versions that reuse memory.
