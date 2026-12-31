# D4: Every solve is refined on pixels by our own small solver

**Status:** proposed, 2026-12-31

## Decision

Closed-form solvers only give starting poses. The answer comes from our own Levenberg–Marquardt solver, on the original pixels, with a robust loss and optional priors.

## Why

- Noise is in pixels, so that's where errors should be measured.
- One solver handles one tag or many, one camera or several, on the floor or in 3D, with or without heading.
- The covariance falls out of the last step.

## Not chosen

- **OpenCV's refinement:** no priors, noise per point, or covariance.
- **GTSAM or Ceres:** a heavy dependency for 3 to 6 unknowns.
- **Generated code, as in PhotonVision:** fast, but fixed sizes, and awkward to change or teach from.

## Consequences

- We maintain a solver. It's small, and tested against numerical derivatives and OpenCV's refinement.
- A little more time per frame than closed form alone. The benchmark measures it.
