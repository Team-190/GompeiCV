# D2: Depends on GompeiLens, not on GompeiDetect

**Status:** proposed, 2026-12-31

## Decision

GompeiSolve uses GompeiLens' lens models directly. It has its own small type for a detected tag, and doesn't depend on GompeiDetect.

## Why

- Refinement needs the lens' derivatives, and GompeiLens has them, tested, for every model.
- A detected tag is an id and four corners. Sharing that type isn't worth tying two repos' versions together.
- Corners can come from elsewhere: a log, a simulator, or a Limelight.

## Not chosen

- **Taking already undistorted directions:** no lens dependency, but noise is in pixels, and it can't be weighted properly after undistortion.
- **A shared types repo:** a fourth repo for one struct.

## Consequences

- Projects copy tags from one struct to the other.
- Both libraries must keep the same corner order and pixel convention, and both test it.
- GompeiLens' `project` functions return new vectors on each call. If that shows up in timing, ask for versions that reuse memory.
