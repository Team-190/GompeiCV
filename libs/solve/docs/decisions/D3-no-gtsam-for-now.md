# D3: No GTSAM for now

**Status:** accepted, 2026-12-31. [D8](D8-no-robot-filter.md) replaces the Kalman filter part: WPILib's pose estimator does that job. Read "the filter" below as that estimator.

## Decision

GompeiSolve has no factor graph and doesn't depend on GTSAM. On the robot, a small Kalman filter combines solves over time. GompeiField's field solve uses GTSAM, in its own repo.

## Why

- Only GompeiField clearly needs a graph. A robot has a known tag map, known camera mounts and a gyro.
- Solving all cameras together, with heading, should cover most of what a sliding window would add. We haven't measured that yet.
- It keeps the robot's build light: no long GTSAM build, and no care needed over which Eigen it uses.

**It isn't because GTSAM didn't work.** A trial with our Eigen 5.0.1 passed on Linux. The write-up is in GompeiField, at `docs/tools/gtsam-trial.md`.

## When to look again

If the filter is measurably worse than it should be, on real logs with a true pose. Typical signs are single tags flipping, late frames, or bad frames that only show up afterwards. Then the choices are:

1. **Our own sliding window on Eigen.** 20 poses on the floor is 60 unknowns, small enough for a dense solve, and the refinement solver already has the corner maths. The new part is folding old poses into a prior correctly.
2. **GTSAM,** as an optional target. Easier once a GTSAM release supports Eigen 5 itself, because its own tests would then cover the combination we use.

## Not chosen

- **GTSAM as an optional target from the start:** the first plan. Nothing on the robot needs it yet.

## Consequences

- Refinement is written so that its corner errors and derivatives can be reused by a window later.
- Record logs with raw corners, not only poses, so either option can be tried on old data.
