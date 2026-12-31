# D1: Detection is its own library, not part of GompeiLens

**Status:** accepted, 2026-12-31. It's still a separate library, but no longer a separate repo ([GompeiCV D1](../../../../docs/decisions/D1-one-repo.md))

## Decision

Tag and object detection live in GompeiDetect. GompeiLens keeps lens models and calibration. Neither depends on the other.

## Why

- Detection turns an image into corners, and GompeiLens starts from corners. Neither needs the other's code.
- Engines and accelerators bring heavy dependencies that only suit some hardware. GompeiLens is one target, so everyone using it would carry them.
- Both projects detect tags today, with different engines and different handling of the half-pixel shift. Sharing it fixes that once.

## Not chosen

- **Inside GompeiLens:** fewer repos, but the dependency problem above.
- **Leaving it in each project:** no shared tests, and no fair way to compare engines.

## Consequences

- One more repo with its own CI and pinned versions.
- GompeiLens keeps its own ChArUco board detection, which is only for calibration.
- The two libraries must keep the same pixel convention ([D4](D4-corner-convention.md)).
