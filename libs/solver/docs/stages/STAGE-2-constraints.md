# Stage 2: constraints and cameras

> **Status:** not started. Design: [Solvers](../SOLVERS.md#solvers-that-use-what-the-robot-knows) and [Integration](../INTEGRATION.md#gompeivision).

## Goal

Use what the robot already knows, use every camera at once, and put it on a robot.

## Tasks

1. **[library]** Priors in the refinement: heading, tilt, height, rough pose. Then `priorPull`.
2. **[library]** The floor solve, with 3 unknowns. Watch for heading crossing ±180°.
3. **[library]** Heading-locked and gravity-aligned solves.
4. **[library]** Angle and distance.
5. **[library]** Several cameras in one solve.
6. **[library]** The turned-around case, and triangulation, for Ground Truth.
7. **[support]** The [benchmark](../TESTING.md#benchmark), including today's methods and scenes with faults.
8. **[support]** Benchmark numbers from an Orange Pi 5 and a Raspberry Pi 5.
9. In GompeiVision: replace the estimators, send heading to it, and gather corners from its camera processes.
10. In GompeiLib: read the new results, and use their standard deviations.
11. **[support]** Record logs with raw corners, odometry and gyro on one clock, and replay them through WPILib's estimator with our standard deviations. They show whether [D8](../decisions/D8-no-robot-filter.md) still holds.

## Exit criteria

- [ ] The benchmark shows which solver to use for each row of [Which one to use](../SOLVERS.md#which-one-to-use), and that table is updated.
- [ ] A 1° mount error and a 20 ms heading delay are in the results, not only corner noise.
- [ ] Two cameras with one ambiguous tag each give one right answer.
- [ ] A robot has driven with it, and the log shows it's no worse than before.
