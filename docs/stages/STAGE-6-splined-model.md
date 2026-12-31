# Stage 6: splined lens model

> **Status:** not started. Needs Stages 1 and 2, but not 3 to 5. Design: [the splined model](../LENS-MODELS.md#splined-planned), [fitting it](../CALIBRATION.md#fitting-the-splined-model), [D8](../decisions/D8-splined-lens-model.md).

## Goal

Calibrate lenses that no formula fits well, and use the splined model only where it helps.

## Deliverables

- The splined model behind the same lens interface
- Its fit, in our own solver
- Several grid sizes as candidates in model choice
- Saving and loading it, and a GompeiVision export that refuses it

## Tasks

1. **[support]** A simulated lens for tests that none of the other models can match, drawn without the library's projection code.
2. **[library]** The splined distortion type: grid size, horizontal field of view and control values. Make the coefficient count a function, since it depends on the grid.
3. **[library]** The cubic B-spline: the value and slope of a surface at a point, from its 4 × 4 control values.
4. **[library]** Projection and its Jacobian, in the [usual column order](../decisions/D5-jacobian-order.md).
5. **[library]** `unproject`, by iterating on our own projection.
6. **[library]** The [two-step fit](../CALIBRATION.md#fitting-the-splined-model), and refusing the model in OpenCV's solver.
7. **[library]** Check √EME where there are no corners: the pull towards zero mustn't make those areas look certain.
8. **[library]** Add the grid sizes to model choice.
9. **[library]** Saving and loading, and the refusal in the GompeiVision export.
10. Measure how many pictures each grid needs, and how long the fit and a guided capture suggestion take. If they're too slow, use only the 32 control values each corner touches when building the matrix, then try Eigen's sparse solver.
11. Compare the models on two separate picture sets from a real camera.

## Tests that must exist

The splined model row in [Testing and CI](../TESTING-AND-CI.md#unit-tests), and the lens, fit and uncertainty rows run on this model too.

## Exit criteria

- [ ] With every control value at zero, it matches a plain stereographic projection.
- [ ] Every Jacobian column matches a numerical derivative.
- [ ] On the simulated lens, its true error is within the target, and lower than every other model's.
- [ ] Model choice picks a simpler model for a lens that a simpler model fits.
- [ ] √EME is high where the pictures have no corners.
- [ ] A suggestion still takes ≤ 1 s on a field laptop with 20 pictures, or the target has been revised with measurements.
- [ ] The number of pictures each grid needs is written into the design doc.
