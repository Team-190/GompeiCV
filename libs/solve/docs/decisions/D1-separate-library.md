# D1: Solving is its own library

**Status:** accepted, 2026-12-31. It's still a separate library, but no longer a separate repo ([GompeiCV D1](../../../../docs/decisions/D1-one-repo.md))

## Decision

Pose solving lives in GompeiSolve, not in GompeiDetect or GompeiLens.

## Why

- GompeiField and GompeiVision need the same solvers, and each has its own plans or code for them.
- Solving starts from corners and a lens model. GompeiDetect stops at corners, and is deliberately independent of GompeiLens.
- Someone who only solves poses, from a log or a Limelight, shouldn't have to build detection engines.

## Not chosen

- **A target inside GompeiDetect:** one less repo, but it would make that repo depend on GompeiLens and outgrow its name.
- **Inside GompeiLens:** it's about one camera, not where things are.
- **Leaving it in each project:** two copies of the maths that's easiest to get wrong.

## Consequences

- One more repo with its own CI and pinned versions.
- GompeiDetect's and GompeiLens' docs should point here for poses.
