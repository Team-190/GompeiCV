# Integration

> **Status:** design draft. No project uses GompeiSolve yet.

## C++

Added with CMake's `FetchContent` ([how](../../../README.md#use-one-from-another-cmake-project)):

```cmake
FetchContent_MakeAvailable(gompeisolve)
target_link_libraries(my_target PRIVATE gompeisolve::frame)
```

Before 1.0 the API can change in any version, so projects pin a commit.

## GompeiField's Ground Truth

| Its plan | Uses |
|---|---|
| The field solve | Starting poses only. The graph is GompeiField's own, with GTSAM |
| Re-solving a bumped camera | The same |
| Multi-view robot solves in 2D and 3D | [Several cameras](SOLVERS.md#several-cameras), turned around |
| Triangulation | The same |
| Robots without tags | [Object solvers](SOLVERS.md#objects) |
| Covariance outputs | Directly. The order already matches |

- **The field solve, tracking and re-localization stay Ground Truth's own,** as its design says. See `docs/tools/field-solve.md` there.
- `project` in its `camera.cpp` has no lens distortion yet. Moving to GompeiLens is already planned there, and comes first.

## GompeiVision

| Today | Becomes |
|---|---|
| `SingleTagPoseEstimator`, `CameraPoseEstimator` | Single-frame solvers |
| `TagAngleCalculator` | GompeiLens' `unproject`, and the angle and distance solver |
| Pose and two errors sent over NetworkTables | Candidates, covariance and the diagnostics worth logging |

- **Each camera runs in its own process.** The manager starts one worker per camera, so nothing sees every camera's corners. Multi-camera solves need a process that gathers them. Corners are small, so sending those is cheap.
- **Heading has to reach the coprocessor,** with timestamps on a shared clock. The floor solve needs it.
- **It applies a minimum uncertainty** before publishing, set from how well the tags are placed. A misplaced tag is wrong by the same amount in every frame, and without a limit the robot's pose estimator would trust it too much.
- **Fisheye** starts working, once the calibration sent to it says which lens model it is.
- It's GPLv3 and we're BSD, which is fine in that direction.

## GompeiLib

Robot code keeps WPILib's pose estimator. It gets better numbers to put in: `xyStdDev` and `thetaStdDev` come from the covariance, and the distance formulas in `VisionConstants` and `LocalizationConstants` can go.

Per-zone estimators (`EstimationRegion`) still work. Solving with only a zone's tags is a filter on the input.

### Bugs to fix without waiting for this

Found by reading on 2026-12-31. **Not reproduced by running.**

| Where | Problem |
|---|---|
| GompeiVision `SingleTagPoseEstimator.cpp:44, 46` | Passes `(tvec, rvec)` to `openCvPoseToWpilib(rvec, tvec)`. 6328's Python helper takes them the other way round |
| GompeiLib `CameraGompeiVision.java:196-197` | The loop over corners uses `i`, the frame, instead of `j`. Only one corner is filled in, and a fifth queued frame would be out of bounds |
| `CameraGompeiVision.java:174` | Tag distance is measured from the camera's place on the robot instead of its place on the field |
| `CameraGompeiVision.java:206` | Passes the camera's field pose where `EstimationRegion` expects its pose on the robot |
| `CameraStaticLimelight.java:95, 132` | `SetIMUMode(name, 190)` looks like it should be `SetThrottle`, as in `CameraMovingLimelight` |

Most are mix-ups between frames or argument orders. That's why transforms here [name both frames](ARCHITECTURE.md#conventions).

## Later

Java bindings, so robot code or a log-replay tool could call the solvers directly. Not planned until something needs them.
