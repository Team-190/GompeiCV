# D6: One solver interface, for OpenCV's solvers and our own

**Status:** accepted, 2026-12-28

## Decision

The fit goes through one solver interface with two implementations: one wrapping `cv::calibrateCamera` and `cv::fisheye::calibrate`, and one of our own. The caller chooses. Errors, covariance and expected mapping error are computed outside the solver.

## Why

- OpenCV's gives a working calibration early, and something to check our own against.
- Our own can add a robust loss, and handles both lens models the same way.
- Computing the uncertainty in one place makes the two comparable.

## Not chosen

- **Only OpenCV's:** no robust loss.
- **Only our own:** nothing to compare with, and a longer wait for a first result.

## Consequences

- Two solvers to maintain, with the same tests run on both.
- The interface is limited to what both can do. Extras are options of our own solver.
- The default is chosen from the accuracy tests once both exist.
