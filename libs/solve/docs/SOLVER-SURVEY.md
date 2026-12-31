# Solver survey

> Looked up on 2026-12-31, and kept as a record. We read this code and these docs. **We didn't run any of it.**

## Summary

| | One tag | Several tags | Uses heading | Uncertainty | Over time |
|---|---|---|---|---|---|
| PhotonVision | IPPE square | SQPnP | Trig solve, constrained solve | None. Ambiguity and pixel error | None |
| 6328 | IPPE square | SQPnP | Tag angles (2025), choosing flips | distance² ÷ tags² | Kalman-style, as in WPILib |
| Limelight | Not published | Not published | MegaTag2 | Published per axis, method not explained | Heading filter on LL4 |
| Us | IPPE square | SQPnP | Tag angles, choosing flips | distance^1.2 ÷ tags² | WPILib's estimator, per zone |
| TagSLAM | Finds a start | Graph | No | From the graph | Graph (GTSAM) |

## PhotonVision

Read at commit `1198b56` ([repo](https://github.com/PhotonVision/photonvision)).

- **Solvers** (`VisionEstimation`, `OpenCVHelp`): IPPE square for one tag, SQPnP for more. Multi-tag can run on the coprocessor or the robot.
- **Robot pose strategies** (`PhotonPoseEstimator`): lowest ambiguity, closest to camera height, closest to a reference pose, closest to the last pose, average weighted by 1 ÷ ambiguity, multi-tag, distance plus heading (trig), and constrained.
- **Constrained solve:** x, y and heading with the robot on the floor. Minimises corner error in normalised image coordinates, plus an optional heading error times a scale factor. CasADi generates the cost, gradient and Hessian for 1 to 10 tags. The solver is Newton's method with regularisation and a step-size search. It needs a starting pose, and returns no error or covariance.
- **Licence:** the repo is GPLv3. The `photon-lib` folder is MIT. The constrained solver and `VisionEstimation` are in `photon-targeting`, whose files carry GPL headers.

## 6328 Mechanical Advantage

[2024](https://github.com/Mechanical-Advantage/RobotCode2024Public), [2025](https://github.com/Mechanical-Advantage/RobotCode2025Public) and [2026](https://github.com/Mechanical-Advantage/RobotCode2026Public) code, all MIT.

- **Northstar** (Python): IPPE square for one tag, SQPnP for several, and tag angles: each corner's undistorted direction plus the IPPE distance.
- **Flips (2026):** needs one error under 0.4 of the other, then takes the pose whose heading is closest to the robot's.
- **Checks (2026):** within 0.5 m of the field, and height between −0.5 and 1.0 m. Vision is ignored for the first 2 s of autonomous.
- **Standard deviations (2026):** 0.01 × distance² ÷ tags² for x and y, 0.03 × the same for heading, times a factor per camera. Heading from a single tag is ignored.
- **Pose estimate (`RobotState`):** the same steady-state gain as WPILib's estimator, with late measurements handled from a buffer. In 2026, wheel movement is scaled down as the robot tilts, reaching zero at 25°.
- **Tag angles (2025):** a pose per tag from its direction, distance and the gyro, kept apart from the main estimate for lining up.
- **Objects (2026):** the middle of a box's top edge, projected to a known height using the camera's pose. Skipped if the robot is tilted more than 5°.
- **GTSAM:** no mention in the 2023 to 2026 Python, Java or C++. The 2027 repo had no code yet.

## Limelight

Closed source. From its [localization](https://docs.limelightvision.io/docs/docs-limelight/pipeline-apriltag/apriltag-robot-localization), [MegaTag2](https://docs.limelightvision.io/docs/docs-limelight/pipeline-apriltag/apriltag-robot-localization-megatag2), [JSON](https://docs.limelightvision.io/docs/docs-limelight/apis/json-results-specification) and [change log](https://docs.limelightvision.io/docs/docs-limelight/software-change-log) pages.

- **MegaTag1:** all visible tags, no heading needed. Can still flip when every tag is on one plane.
- **MegaTag2:** takes the robot's heading each frame. Works from one tag without flips. Relies on the heading being right.
- **Neither solver is named or explained,** and nor is how ambiguity or standard deviations are worked out.
- **Outputs worth matching:** standard deviations for both, tag count, span, average distance and area, per-tag ambiguity, and poses in several frames.
- **Heading on the LL4:** mixes its own gyro with an outside heading or MegaTag1's, with a complementary filter.
- **Details worth copying:** the capture time is the middle of the exposure, and heading is interpolated between the two nearest samples.
- **Examples in its docs** reject frames when turning faster than 360°/s or 720°/s, depending on the page, and use 0.5 to 0.7 m standard deviations.

## TagSLAM

[Repo](https://github.com/berndpfrommer/tagslam), [paper](https://arxiv.org/abs/1910.00679). Apache 2.0, and a ROS package.

- Bodies, cameras and tags are unknowns in a GTSAM graph. A body can be fixed or moving, and tags belong to bodies.
- Factors: tag projection, absolute and relative pose priors, measured distances and coordinates. It can take odometry.
- Wrote its own GTSAM lens classes for more distortion coefficients and for fisheye.
- The paper warns that a bad starting value can make the optimiser fail or settle in the wrong place. A good part of the code is about starting values.

## GTSAM

[4.3.0](https://github.com/borglab/gtsam/releases), released 2026-09-18. BSD.

- **For robots on a floor:** `PlanarProjectionFactor`, with versions for a known tag, an unknown tag, and an unknown camera mount and lens. Takes the four-coefficient `Cal3DS2` lens.
- **For 3D:** `GenericProjectionFactor`, also with a camera mount.
- **For time:** `BetweenFactor`, `IncrementalFixedLagSmoother` and `BatchFixedLagSmoother`.
- **For outliers:** robust losses, and `GncOptimizer`.
- **For later:** rolling shutter and mount-calibration factors, in the unstable folder.

## OpenCV 4.10

From the [header](https://github.com/opencv/opencv/blob/4.10.0/modules/calib3d/include/opencv2/calib3d.hpp).

- `solvePnPGeneric` returns every solution and its error. `solvePnPRansac` returns which points fit. `solvePnPRefineLM` and `solvePnPRefineVVS` refine a pose.
- DLS and UPnP are marked as broken, and run EPnP instead.
- None of them take priors, a noise per point, or return a covariance.

## Our own code

- **GompeiVision:** a C++ version of Northstar's three solvers. It has the same outputs.
- **GompeiLib:** the same flip rule as 6328, with the same 0.4. It uses a distance exponent of 1.2 where 6328 uses 2. Pose estimates per field zone are our own addition. So are the corrections for a Limelight on a turret.
- **Bugs found on the way** are listed in [Integration](INTEGRATION.md#bugs-to-fix-without-waiting-for-this).
