# Stage 1: calibration from saved pictures

> **Status:** in progress: the corners-only test data, the solver interface, the OpenCV solver, and the covariance and EME are written; our own solver is next. Design: [Calibration](../CALIBRATION.md).

## Goal

Give the library a folder's worth of board pictures and get back intrinsics, how much to trust them, and a file other projects can read.

## Deliverables

- Board description and detection
- The solver interface, with an OpenCV solver and our own
- The fit, for a chosen model, with its covariance and √EME
- The saved calibration format, its schema, and an export for GompeiVision
- Synthetic board pictures for tests, and a first recorded set

## Tasks

1. ✅ **[library]** Corners-only test data: project a board with known intrinsics and add noise. The fit can then be written before detection.
2. ✅ **[library]** The [solver interface](../CALIBRATION.md#the-fit), then the OpenCV solver behind it.
3. ✅ **[library]** The information per picture, the covariance and EME. Check EME against many simulated calibrations.
4. **[library]** Our own solver ([plan](#plan-for-our-own-solver)), using the same information matrices. It can lock any parameter and take a weak prior, which the [splined model](STAGE-6-splined-model.md) needs later. Run the OpenCV solver's tests on it, and compare the two. Its prior on the distortion coefficients keeps the rational models from [breaking down inside the picture](../CALIBRATION.md#expected-mapping-error-eme). Use the same one in the uncertainty.
5. **[library]** The board type and ChArUco detection, with a reason for each rejected picture.
6. **[library]** Reject pictures that fit far worse than the rest, and list them in the result.
7. **[support]** Link `opencv::objdetect` (already defined in `cmake/OpenCV.cmake`), and add a CI project that embeds Lens with its own OpenCV targets.
8. **[support]** The synthetic picture drawing, kept separate from the library's projection code.
9. **[library]** Settle the [saved format](../INTEGRATION.md#saved-calibrations), then write saving, loading and the GompeiVision export, which refuses fisheye.
10. Print and measure a board, and record a first set of pictures with a real camera.
11. **[support]** Measure the corner noise of several real cameras, and test the solvers with it ([plan](#plan-for-real-corner-noise)).

## Plan for our own solver

Task 4, in the order to code it. It hasn't been prototyped, so numbers marked "estimate" have to be measured.

### The maths

Minimise, over the intrinsics and one board pose per picture:

```
Σ |projected − seen|²  +  σ² Σ (coefficient / 0.3)²
```

The second part is the prior, which pulls the distortion coefficients towards zero. `fx`, `fy`, `cx` and `cy` have none, because a standard deviation of the picture's width does almost nothing.

Each pose only affects its own picture, so a step removes the poses first. `Jc`, `Je` and `σ` are as in [Uncertainty](../CALIBRATION.md#uncertainty), and `r` is the picture's errors:

1. For each picture, add the damping's rows under `Je`, and zeros under `Jc` and `r`.
2. Use `remainder()` to take `Je` out of `Jc` and `r`.
3. Stack what's left of every picture with the rows for the prior and the damping, and solve for the intrinsics' step by QR.
4. Go back to each picture and solve for its pose's step.

Without damping, the second step gives the same matrices as `viewInformation`. It never forms `JᵀJ`, which would make the rational models harder to solve accurately.

### Steps

| # | Write | Check |
|---|---|---|
| 1 | ✅ **[support]** Move `checkInput` out of `opencv_solver.cpp`, so both solvers share it. Let the tests include `src/` | The existing tests pass |
| 2 | ✅ **[library]** Errors and cost. The cost is infinite if a corner is behind the camera or isn't finite | The true camera costs nothing. A corner behind the camera costs infinity |
| 3 | ✅ **[library]** One damped step, given which columns are free | It matches solving the whole problem at once. Undamped, it matches `viewInformation`. Locked parameters don't move |
| 4 | **[library]** The loop: take a step if it lowers the cost, and raise the damping if not. Stop when a step barely helps, or after 100 (estimate) | From a nearby start, it recovers every test camera |
| 5 | **[library]** [The start](#the-start) | It converges for every test camera |
| 6 | **[library]** The `Solver` class: start, fit, `isDegenerate` and errors | It's in `Solvers` in `solver_test.cpp`, and passes every test there |
| 7 | **[support]** Compare it with OpenCV's solver | Without the prior, its cost is no higher, and the two cameras map pixels nearly the same |
| 8 | **[support]** Simulate the rational models with the prior in both the fit and the EME | At most 8% break down, and √EME is within 5% of the true error, as the [scratch fitter found](../CALIBRATION.md#expected-mapping-error-eme) |

### The start

- **With a guess:** unproject the corners, then find each pose with `cv::solvePnP` and SQPnP, which doesn't need a flat board.
- **Without one:** put the centre in the middle of the picture, with no distortion. Try about 10 focal lengths from 0.3 to 4 times the picture's width (estimate), and keep the one with the lowest cost. This is the same for fisheye.
- **Then fit twice:** first with the coefficients locked, then with the lens model's free. The [splined model](STAGE-6-splined-model.md) needs two fits like this too.

### Easy to get wrong

- **Corners behind the camera** have no pixel and a Jacobian of zero. Leaving them out would make a bad step look like a good one.
- **Face-on pictures** have to give `DegenerateViews`, so check `isDegenerate` even if the loop runs out of steps.
- **Rotation vectors** stop working at a full turn. Wrap any that are longer than π.
- **`k1` and `k4`** do opposite things when there's no distortion yet, so the first step depends on the damping and the prior.
- **A wrong starting pose** could settle on a flipped board. If a test shows it, try both of IPPE's poses.

### Proposed choices

- **`σ` in the prior:** the corner noise isn't known before the fit. Fit with 0.2 px, estimate it from the errors, then fit once more from there.
- **The prior in `uncertainty()`:** it's fixed at 1 now. Make it an argument that defaults to 1, so results for OpenCV's solver don't change and ours can pass 0.3. This changes a public function, so settle it first.
- **Name:** `LeastSquaresSolver`, with the prior's standard deviation as an option.
- **Robust loss:** after step 8, because it would make the two solvers harder to compare.

## Plan for real corner noise

Task 11. The tests' noise is Gaussian and independent, which real corners only roughly are. Adding recorded errors to synthetic corners gives realistic noise and a camera we know the true answer for.

It needs a finished solver (task 4). Recording can start before that, with OpenCV's ChArUco detector and `OpenCVSolver`. Keep the pictures, because the noise depends on the detector and has to be measured again once ours exists (task 5).

### Measure

Start with two or three cameras that differ a lot: one from the robot, a wide or fisheye one, and a cheap webcam. Lock the focus, exposure and gain.

| Set | How | What it shows |
|---|---|---|
| **Still** | Fix the camera and board, take about 100 pictures, and see how far each corner moves from its average. Repeat at several distances, tilts, places in the image and light levels | Random noise only, because anything systematic is the same in every picture |
| **Varied** | Calibrate from a normal set, and keep each corner's error | The random noise, and the lens model's mismatch, a bent board, blur and detector bias |

The varied set's errors are a little too small, because the fit follows some of the noise. They also depend on the lens model that was fitted.

### Record

- **For each corner:** the picture, corner id, pixel and board point.
- **For each set:** the camera, lens, resolution, exposure, gain, light, board measurements, and the detector's version and settings.

### Test

1. **Replay:** add recorded errors to synthetic corners, in place of `addNoise`. Take them from corners with a similar tilt and place in the image, and keep each picture's errors together, so that shared errors stay shared.
2. **Exaggerate:** model what the recordings show, such as noisier edges, a shift for each picture, or a few corners several pixels off. Turn each one up until the solver fails.
3. **Compare** the true mapping error, how often the fit fails, and whether √EME still agrees with the true error. √EME assumes independent noise, so it's likely to go wrong first.

## Tests that must exist

The detection, fit, uncertainty and saved format rows in [Testing and CI](../TESTING-AND-CI.md#unit-tests), and the corners-only and synthetic picture [accuracy tests](../TESTING-AND-CI.md#accuracy-tests).

## Exit criteria

- [ ] Both solvers pass the same accuracy tests, and swapping them changes no other code.
- [ ] Synthetic pictures give a true error within the target, for both models, or the target has been revised with measurements.
- [ ] √EME agrees with the simulated error well enough to rely on, with the measured gap written into the design doc.
- [ ] Two separate picture sets from one real camera agree within their stated uncertainty.
- [ ] GompeiVision runs with an exported calibration.
