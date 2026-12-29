# Stage 2: guided capture and model choice

> **Status:** not started. Needs Stage 1. Design: [Guided capture](../CALIBRATION.md#guided-capture), [Model choice](../CALIBRATION.md#model-choice), [the session](../ARCHITECTURE.md#the-calibration-session).

## Goal

Tell someone where to hold the board next, stop when more pictures won't help, and pick the lens model for them.

## Deliverables

- Next pose selection from a list of candidates
- Automatic model choice
- The calibration session, with its states, commands and snapshot
- A simulated camera and person for tests

## Tasks

1. **[library]** The candidate list: image position, distance and tilt, relative to the board's size and the current intrinsics.
2. **[library]** Filter out candidates the camera couldn't use, including points past where the distortion folds back.
3. **[library]** Score each by the EME after adding it, and return the best. Compare with random poses in simulation.
4. **[library]** The first few poses, before there's a fit.
5. **[library]** Model choice on left-out pictures, keeping the simplest model that isn't clearly beaten.
6. **[library]** When to stop.
7. **[library]** The session: its states first, as plain logic with tests, then the worker thread.
8. **[support]** The nightly accuracy job with many simulated cameras.

## Tests that must exist

The guidance, model choice and session rows in [Testing and CI](../TESTING-AND-CI.md#unit-tests), and a whole guided session with the simulated camera.

## Exit criteria

- [ ] Guided poses reach the target √EME in fewer pictures than random ones, averaged over simulated cameras.
- [ ] Model choice picks the right model for simulated narrow, wide and fisheye lenses, or a simpler one that isn't clearly worse.
- [ ] A suggestion takes ≤ 1 s on a field laptop with 20 pictures.
- [ ] The session passes the sanitizer build with commands coming from several threads.
