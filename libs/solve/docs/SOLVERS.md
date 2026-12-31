# Solvers

> **Status:** design draft. IPPE square, IPPE and SQPnP are written, in `closed_form.hpp`. Built in Stages [1](stages/STAGE-1-single-frame.md), [2](stages/STAGE-2-constraints.md) and [4](stages/STAGE-4-objects.md). What others use is in the [survey](SOLVER-SURVEY.md).

## Which one to use

| Situation | Solver |
|---|---|
| Heading known well, robot on the floor | Floor solve with a heading prior |
| Robot tipping, climbing or crossing a bump | Full 6-DoF, with roll and pitch priors from the gyro |
| Heading unknown, such as at power-on | Full 6-DoF from as many tags and cameras as possible |
| One tag, far away | Angle and distance, or the floor solve |
| Fixed camera looking at known marks | Full 6-DoF |

These are expectations. The [benchmark](TESTING.md#benchmark) decides.

## How a solve runs

1. Drop tags that aren't in the map, and corners that aren't finite.
2. Turn corners into directions with GompeiLens' `unproject`. This is where lens distortion is dealt with, for any lens model.
3. **Closed form:** get one or more starting poses, with an identity camera matrix.
4. **Refine** each on the original pixels with GompeiLens' `projectWithJacobian`, a robust loss and any priors.
5. Merge candidates that landed in the same place, and rank the rest.
6. Work out the [covariance and diagnostics](RESULTS.md).

**Step 4 is the point.** GompeiVision, 6328 and PhotonVision's multi-tag solve all publish step 3's answer. Refining on pixels puts the noise where it really is, and gives a covariance almost for free.

## Closed-form solvers

All from OpenCV 4.10, wrapped so that they take and return our types.

| Solver | Needs | Returns | Good for |
|---|---|---|---|
| IPPE square | One tag | 2 poses | The default for one tag |
| IPPE | 4+ points on one plane | 2 poses | Several tags **on the same wall**, which can flip just like one tag |
| SQPnP | 3+ points | 1 or more | The default for several tags. Not for one |
| EPnP | 4+ points | 1 | Fast with many points |
| P3P, AP3P | 3 points | Up to 4 | Inside RANSAC |
| Iterative | 4+ points on a plane, 6+ otherwise, or 3 with a guess | 1 | Comparison with our own refinement |
| RANSAC, USAC | 4+ points | 1, and which points fit | A wrong tag among several |

**Faults found in OpenCV's, and how we avoid them.** They show up with perfect corners, so mostly in simulators:

- **IPPE square loses the pose** when a level camera sees an upright tag, because the rotation is then almost exactly 180°, and OpenCV can't turn that into a rotation vector accurately. We run its general IPPE instead, with the points' frame turned to face the same way as the camera. On 20,000 noisy tags the two gave the same poses to within 5e-11, and the general one took 13 µs instead of 6.
- **IPPE can return NaN** when an edge of the tag is exactly level with the image. The points' frame is turned another 0.5 rad to avoid that.
- **SQPnP can pick the wrong flip of a single tag** far from the field's origin, in 6.5% of perfect scenes. Giving it points relative to their middle fixes that. With real noise it still picks the wrong one of the two at times (15% in one test, with tags 1.5 to 4.5 m away), and returns only that one. Use IPPE square for one tag.

Left out: OpenCV's DLS and UPnP, because its own header calls them broken and quietly runs EPnP instead.

## Refinement

Our own small Levenberg–Marquardt solver over 3 or 6 unknowns, used by everything on this page.

- **Unknowns:** x, y, heading (floor) or a full pose.
- **Measurements:** both pixels of each corner, divided by that corner's noise.
- **Priors:** heading, roll and pitch, height, or a rough pose, each divided by its own standard deviation.
- **Robust loss:** Huber by default, with Cauchy, Tukey and none as options.
- **Settings:** iteration limit, tolerances, loss and its threshold.

It's our own because a problem this small doesn't need a solver library ([D4](decisions/D4-refine-on-pixels.md)).

## Solvers that use what the robot knows

| Solver | Fixed | Solved | Compare with |
|---|---|---|---|
| **Floor** | Height, roll, pitch | x, y, heading | PhotonVision's constrained solve, heading free |
| **Floor with heading prior** | Height, roll, pitch | x, y, heading pulled towards the gyro | PhotonVision's constrained solve. Probably close to MegaTag2, whose method isn't published |
| **Heading locked** | All rotation | x, y, and z if asked | |
| **Gravity-aligned** | Roll and pitch, from the gyro | x, y, z, heading | |
| **Angle and distance** | All rotation | x, y from one tag's direction and distance | 6328's 2025 tag angles, PhotonVision's trig solve, our `EstimationRegion` |

- **Priors have real units.** PhotonVision's heading weight is a bare scale factor. Ours is a standard deviation in radians, so it can come from the gyro's datasheet.
- **No limit on tags.** PhotonVision's version has generated code for 1 to 10. Writing the derivatives by hand avoids that.
- **Heading has to be from the capture time.** At 360°/s, 10 ms of error is 3.6°. The caller interpolates, since it has the gyro's history.
- **A wrong heading gives a wrong position that looks certain.** The result reports how hard the measurements pull against each prior ([Results](RESULTS.md#diagnostics)).

## Several cameras

Give it any number of `CameraView`s from the same moment and it solves **one** robot pose from every corner in all of them. It's better than solving per camera and averaging:

- Two cameras with one tag each can settle each other's flips.
- Each camera's weak direction is covered by the others.
- A camera that disagrees with the rest shows up in its own residuals.

Views taken at different times need the robot's movement between them. Either pass each view's `robotFromCamera` with that movement included, or solve each and let the robot's pose estimator combine them.

The same code turned around solves Ground Truth's case: several fixed cameras and one moving tag body. **Triangulating** single points from two or more cameras is included as well.

## Choosing between flips

One tag, or several on one plane, can fit two poses almost equally well. The solver returns both. These choose between them, separately or together:

| Rule | Who uses it now |
|---|---|
| Error ratio between the two | PhotonVision, 6328, us |
| Closest to the known heading | 6328, us |
| Closest to the camera's known height | PhotonVision |
| Closest to a reference pose | PhotonVision |
| Agrees with gravity | |
| Inside the field, and near the floor | 6328 |
| Agrees with another camera or tag | |

**Note on the error ratio:** 6328 and we throw both poses away when the errors are close, even if the heading would settle it. With a good heading that's lost data. The benchmark should show how much.

## Rejecting bad measurements

From cheapest to most thorough:

1. **Checks:** outside the field, wrong height, too tilted. Limits come from the caller.
2. **Robust loss,** always on.
3. **Leave a tag out:** solve without each tag, and drop one that's far from what the rest predict. Works from three tags, or two with priors.
4. **RANSAC,** for many tags.

Everything rejected is [reported with its reason](RESULTS.md#diagnostics).

## Objects

A box from GompeiDetect isn't a set of exact points, so these return a position and never a full pose.

| Solver | Needs | Notes |
|---|---|---|
| **Floor projection** | Camera pose, the height of the point seen | 6328's 2026 method. Error grows quickly near the horizon, and the covariance shows it |
| **Known size** | The object's real size | For balls. Works off the floor. Weak at long range |
| **Both together** | | Weighted by their covariances |
| **Several views** | Two or more cameras | Triangulation |

Matching objects between cameras or frames is tracking, so it stays in the projects.

## Kept only for comparison

The benchmark also runs what teams use today, so an improvement can be measured: lowest-ambiguity tag, average of tags weighted by ambiguity, IPPE and SQPnP without refinement, and hand-tuned standard deviations (6328's and ours). Averaging poses isn't offered as a solver, because solving all the corners together uses the same data better.
