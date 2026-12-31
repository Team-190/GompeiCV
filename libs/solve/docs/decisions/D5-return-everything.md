# D5: Return every candidate and a computed covariance

**Status:** proposed, 2026-12-31

## Decision

A solve returns all plausible poses, each with a 6×6 covariance, plus diagnostics. Choosing a flip is a separate step with its own functions.

## Why

- The best way to choose a flip depends on what the caller knows. A thrown-away candidate can't be recovered.
- Hand-tuned standard deviations miss viewing angle, resolution and tag size, and need tuning again for each camera.
- At an event, "why did the pose jump?" needs an answer from the log.

## Not chosen

- **One pose and an ambiguity number:** what most teams have now.
- **A single quality score:** hides which direction is weak.

## Consequences

- Results are bigger. Projects choose what to publish.
- The covariance is only as good as the corner noise and tag placement put in, so those have to be measured.
- Tests check that the covariance is honest.
