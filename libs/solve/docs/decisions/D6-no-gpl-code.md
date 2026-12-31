# D6: Stay BSD, with no code from GPL projects

**Status:** proposed, 2026-12-31

## Decision

GompeiSolve is BSD 3-Clause. We don't copy or translate code from PhotonVision's GPL parts, including its constrained solver and the script that generates it.

## Why

- GompeiField has no licence yet, and this library shouldn't choose one for it.
- The method itself, minimising corner error with the robot on the floor, is standard, and we want a different version of it anyway: real units, any number of tags, any lens, and a covariance.

## Not chosen

- **Going GPL:** GompeiVision already is, but every other user would have to follow.

## Consequences

- Whoever writes the floor solver works from [our design](../SOLVERS.md#solvers-that-use-what-the-robot-knows), not from PhotonVision's source.
- 6328's code and `photon-lib` are MIT, and TagSLAM is Apache 2.0. Anything taken from them keeps its notice.
