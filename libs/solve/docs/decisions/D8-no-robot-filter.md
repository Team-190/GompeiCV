# D8: No robot filter

**Status:** accepted, 2026-12-31. Replaces the Kalman filter part of [D3](D3-no-gtsam-for-now.md), and the exception for it in [D7](D7-solve-dont-track.md).

## Decision

GompeiSolve doesn't combine solves with odometry over time. It gives a pose and its uncertainty for one moment, from one camera or several. On the robot, WPILib's pose estimator combines those with odometry, in GompeiLib's `Localization`.

## Why

- WPILib's estimator already does the job. We hadn't measured that ours would do better.
- A filter on the coprocessor would need odometry sent to it, and robot code would need a way to use its pose instead of `Localization`'s. We want to leave GompeiLib's vision subsystem mostly as it is.
- Only the robot would use it. Ground Truth has its own tracking.
- Without it, nothing here keeps state between frames.

## Not chosen

- **Our own Kalman filter over x, y and heading:** the first plan, as Stage 3. It would have used the full covariance, tracked its own uncertainty, and compared both candidates with where it expected to be.

## Consequences

- WPILib's estimator takes x, y and heading standard deviations separately, so "sure sideways, unsure in distance" is partly lost.
- GompeiVision has to choose between flips, and bad poses have to be rejected before they reach the estimator.
- Frames aren't independent: a tag that's 3 cm off is 3 cm off in every one. GompeiVision applies a [minimum uncertainty](../INTEGRATION.md#gompeivision) so the estimator doesn't trust it too much.
- Stage 3 is gone. Stage 4 keeps its number.

## When to look again

If logs with a true pose show that WPILib's estimator limits accuracy, even with good standard deviations. [Stage 2](../stages/STAGE-2-constraints.md) records the logs to check that with.
