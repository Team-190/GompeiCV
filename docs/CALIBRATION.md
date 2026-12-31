# Calibration

> **Status:** in progress: the fit with OpenCV's solvers and the uncertainty are written, the rest is a design draft. Fitting is [Stage 1](stages/STAGE-1-calibration.md); guided capture and model choice are [Stage 2](stages/STAGE-2-guided-capture.md). Every number marked "estimate" has to be measured before we rely on it.

Calibration finds a camera's [intrinsics](LENS-MODELS.md#intrinsics) from pictures of a flat ChArUco board. It takes images or already detected corners, and doesn't care where they came from.

## Goals

| Goal | Target (first estimate) |
|---|---|
| Expected error across the image, √EME | ≤ 0.2 px |
| True mapping error on synthetic pictures, RMS | ≤ 0.3 px |
| Pictures for a guided calibration | ≤ 20 |
| Time from a picture to the next suggestion | ≤ 1 s on a field laptop |

## The board

A ChArUco board is a chessboard with ArUco markers in its white squares. The markers identify each corner, so a board that's partly out of the picture still counts. That matters because the edges of the image are where distortion is largest.

The board description holds the squares across and down, the square and marker sizes in metres, the ArUco dictionary, and whether it uses the legacy pattern. OpenCV changed the pattern for boards with an even number of rows after 4.6.0, so a board printed from an older version needs `setLegacyPattern()`.

- **Measure the printed board.** A wrong size for the whole board only scales the board poses. A printer that stretches one direction, or a board that isn't flat, damages the intrinsics.
- Mount it on something stiff.

## Detection

`cv::aruco::CharucoDetector::detectBoard` returns corners and their ids. It's in OpenCV's `objdetect` module, which is in the pinned package.

A picture is rejected, with a reason the screen can show, if it has too few corners, if its corners are all on one line, or if its size differs from the first picture's. Corner coordinates use the [pixel convention](LENS-MODELS.md#conventions) above.

## The fit

Find the intrinsics, and one board pose per picture, that minimise the distance between detected corners and projected ones.

There's one solver interface with two implementations ([D6](decisions/D6-solver-interface.md)):

| Solver | For | Against |
|---|---|---|
| **OpenCV's solvers** (`cv::calibrateCamera`, `cv::fisheye::calibrate`) | Written and widely used | Two interfaces, no robust loss, and no full covariance |
| **Our own** (Levenberg–Marquardt on our Jacobian) | One path for both models, robust loss, covariance directly | More to write and prove |

Only our own can fit the [splined model](#fitting-the-splined-model).

- **In:** the corners of each picture, the image size, the lens model (one row of the [model choice table](#model-choice), which sets the free coefficients), and optionally a starting guess.
- **Out:** the intrinsics and one board pose per picture, or a reason it failed.

The interface has only what both can do. Errors, covariance and EME are computed afterwards from our Jacobian, by the same code for either solver, so their results can be compared directly. OpenCV's is written first, and our own is then tested against it. A robust loss is an option of our own solver, not of the interface.

### Fitting the splined model

Planned for [Stage 6](stages/STAGE-6-splined-model.md), in our own solver only ([D8](decisions/D8-splined-lens-model.md)). Two steps, as [mrcal](https://mrcal.secretsauce.net/splined-models.html) does it:

1. Keep every control value at zero, and fit `fx`, `fy`, `cx`, `cy` and the board poses.
2. Lock `fx`, `fy`, `cx` and `cy`, then fit the control values and the poses. The correction can do nearly everything those four can, so leaving them all free has no single answer.

The second step also pulls the correction weakly towards zero. Without that, control values with no corners near them could be anything, and the fit couldn't be solved. mrcal pulls harder on the part of the correction that goes around the axis than on the part that points away from it, because otherwise the fit can roll the camera and twist the correction to cancel it.

**That pull isn't information from the pictures.** Where there are no corners it's all there is, so it must not make √EME look good there.

**Grid size.** A finer grid follows the lens more closely, but shares the same corners among more values, so noise grows. Use the coarsest grid that leaves no pattern in the errors. A dense matrix should be enough at the sizes below.

### Result

Intrinsics, image size, the board pose and error for each picture, the overall RMS error, the covariance of the intrinsics, √EME, and the library version. Saved as described in [Integration](INTEGRATION.md#saved-calibrations).

A low RMS error on its own **doesn't** mean a good calibration. A few pictures of a centred board can fit closely and say almost nothing about the image's edges. √EME is the number to show people.

## Uncertainty

For one picture, `Jc` holds the Jacobian's intrinsics columns and `Je` its board pose columns. The picture's information about the intrinsics, once its unknown pose is accounted for:

```
A = (JcᵀJc − JcᵀJe (JeᵀJe)⁻¹ JeᵀJc) / σ²
```

`σ` is the corner noise in pixels, estimated from the fit's residuals and corrected for the number of parameters. Information adds up over pictures, plus a weak prior so that it can be inverted when there are only a few:

```
L = prior + Σ A          covariance = L⁻¹
```

Compute these with a decomposition, not by forming inverses.

### Expected mapping error (EME)

A covariance over focal lengths and distortion coefficients is hard to read, since its parameters have different units and partly cancel out. EME turns it into pixels: how far, on average over the image, a pixel is expected to be off.

```
EME = trace(L⁻¹ H)
```

`H` is the formula for `A` again, on an even grid of `N` pixels, with a small camera rotation in place of the board pose and divided by `N` instead of `σ²`. The rotation is there because a small error that acts like turning the camera gets absorbed when the camera's pose is found later.

EME is in squared pixels, so show its square root. Dividing by `N` makes that the distance a pixel is expected to be off by. `2N` would give the error along one axis, which is √2 smaller.

**Checked in simulation**, with 0.2 px of noise and 20 pictures unless it says otherwise. The number is √EME divided by the true RMS error, so 1 is perfect:

| Model | √EME ÷ true error |
|---|---|
| Radial, 2 terms | 0.98 |
| Fisheye | 1.01 |
| Rational, with or without thin prism and tilt | 1.00 to 1.09, for two lenses |

The rational numbers come from a scratch fitter that reaches the same answers as OpenCV's, because OpenCV's takes seconds per fit. The tests repeat the check with OpenCV's solver and 8 pictures.

**The rational models can break down inside the picture.** They divide by `1 + k4 r² + k5 r⁴ + k6 r⁶`, and a fit can put a zero of that in the picture and still match every corner, usually past the last corner the board reached. Pixels near it are wrong by any amount, and EME there can be far too high, far too low or negative. So there's no EME, and no covariance, if the denominator drops below 0.3 anywhere in the picture, or if some of the picture's pixels have no direction. That's common: with 20 pictures it was about 25% of the fits for a lens that needs the rational model, and about 65% for one that doesn't. Reaching the picture's corners with the board, or using a simpler model, avoids it.

**The prior's standard deviations** are 1 for each distortion coefficient, and the picture's width for `fx`, `fy`, `cx` and `cy`. The EME assumes the fit had the same prior, which OpenCV's solver can't take. Our own solver can. With a standard deviation of 0.3 in both the fit and the EME, only 0 to 8% of the rational fits broke down, and √EME was within 5% of the true error for the rest.

**Source:** [Hagemann et al., 2021](https://arxiv.org/abs/2107.13484), which defines the mapping error as a minimum over that rotation and gives `EME = trace(Σ^½ H Σ^½)`, the same as `trace(ΣH)`. It doesn't say how the rotation enters `H`. Removing it with the same formula as the board pose is our reading, so a test has to check EME against simulated calibrations.

**Known limit:** the paper warns that the standard covariance used here tends to *underestimate* the uncertainty, and proposes a bootstrap instead. We start with the standard one, and add the bootstrap if simulations show it's needed.

## Guided capture

After each picture, choose where to hold the board next:

1. Refit with every accepted picture.
2. Go through a fixed list of candidate board poses: different places in the image, distances and tilts.
3. Drop the ones the camera couldn't use. Every corner counted must be in front of the camera and inside the image, and enough of them must be left.
4. For each one, compute `A` from the current intrinsics and work out the EME *as if* that picture had been taken.
5. Suggest the pose with the lowest EME.

It's greedy, one picture at a time. No detection runs on candidates, so it's only small matrix work.

The idea comes from [Calibration Wizard](https://arxiv.org/abs/1811.03264) (Peng and Sturm, 2018), which picks the pose that most reduces the parameters' total variance. Hagemann et al. suggest reducing the error in the image instead, which is what we do. Two differences from Calibration Wizard:

- It searches all poses with a global optimizer. We use a list, which is simpler and only offers poses a person can hold.
- It models corners getting harder to find at steep angles. We start by limiting the tilt in the list.

**Starting out:** with no pictures there are no intrinsics to project candidates with. Begin with a guess from the image size and a few fixed poses, tilted ones included. A flat, face-on board can't separate focal length from distance.

**Showing it:** the screen draws the suggested board outline over the live picture. A picture that doesn't match the suggestion is still used if it's good, and the next suggestion takes it into account.

## Model choice

More coefficients always fit the calibration pictures better, even when they only follow noise. So models are compared on pictures left out of the fit:

1. Split the pictures into groups. For each group, fit on the others.
2. Score the group. Each left-out picture still needs its board pose, so find the pose from some of its corners and measure the error on the rest.
3. Find the model with the lowest average error.
4. Keep the **simplest** model that isn't clearly worse than it. Proposed: within one standard error.

| Candidate | Free coefficients |
|---|---|
| Radial, 2 terms | k1, k2 |
| + tangential | k1, k2, p1, p2 |
| + third radial term | k1, k2, p1, p2, k3 |
| Rational | the above, k4, k5, k6 |
| Rational + thin prism | the above, s1–s4 |
| Full | all 14, with tilt |
| Fisheye | its own k1–k4 |
| Splined, from Stage 6 | control values on a 10 × 8, 16 × 12 or 24 × 17 grid (first guess) |

Fisheye isn't an extension of the others, but it has few coefficients, so ranking by count still works. If every model has a clear pattern left in its errors, say so instead of quietly picking the least bad one.

EME can't make this choice. It assumes the model is right and only measures the noise.

## When to stop

Proposed: stop suggesting when √EME is below the target **and** the model choice has stayed the same for the last few pictures. If the best candidate would barely lower the EME and the target isn't met, say that too, since more pictures won't help much. The person can stop early or carry on.

## Risks

| Risk | What we do |
|---|---|
| Board not flat or not measured | Mounting and measuring instructions, and a warning when the errors follow a pattern across the board |
| Motion blur or rolling shutter | Ask for a still board, and check that corners have stopped moving before taking a live picture |
| Focus or zoom changed after calibrating | Tell people to lock the lens. The result can't detect it |
| EME is too optimistic | Compare it with simulated calibrations, then consider the bootstrap |
| Bad detections pull the fit | Reject pictures with an error far above the others, and list them |

## Open questions

- Which solver is the default once both exist? Decide from the accuracy tests.
- Which candidate poses, and how many?
- The size of the prior, and of the grid for `H`.
- For the splined model: which grid sizes, how many pictures each needs, and how strong the pull towards zero is.
