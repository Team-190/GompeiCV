# D8: A splined lens model, fitted by our own solver

**Status:** accepted, 2026-12-31. Adds to [D2](D2-one-lens-interface.md) and [D6](D6-solver-interface.md).

## Decision

Add a third lens model, a [splined stereographic one](../LENS-MODELS.md#splined-planned) like [mrcal's](https://mrcal.secretsauce.net/splined-models.html). Only our own solver fits it. The grid size is configurable, and [model choice](../CALIBRATION.md#model-choice) decides whether a camera gets it. It's built in [Stage 6](../stages/STAGE-6-splined-model.md).

## Why

- A real lens doesn't have to follow a formula. When it doesn't, the formula leaves an error that more pictures can't remove.
- In [mrcal's example](https://mrcal.secretsauce.net/tour-initial-calibration.html), a splined model lowered the RMS error from 0.41 px, with OpenCV's 8 coefficients, to 0.25 px on the same pictures. It also fitted the edges better.
- OpenCV's calibration functions only fit OpenCV's own models, so the solver has to be ours.

## Not chosen

- **The finest grid possible:** the same corners are shared among more values, so noise grows once the grid can already follow the lens. The best grid is the coarsest that leaves no pattern in the errors.
- **Using mrcal itself:** its documentation covers installing it on Debian and Ubuntu, and we also ship on Windows.
- **A sparse solver from the start:** more to write, and CHOLMOD, which mrcal uses, would have to be packaged for every platform. We start dense. If that's too slow, Eigen has a sparse solver and is already a dependency.
- **Replacing the other models:** they need fewer pictures, and other software can read them.

## Consequences

- The solver interface now has a model that only one solver supports. OpenCV's solver must refuse it.
- The number of intrinsics depends on the grid as well as the model, so it's no longer a constant per type.
- Our solver must be able to lock parameters and take a weak prior.
- GompeiVision can't read a splined calibration, so its export must refuse one.
- Expect to need more pictures than for the other models. How many has to be measured.
