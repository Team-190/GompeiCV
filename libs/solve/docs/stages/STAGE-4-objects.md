# Stage 4: objects

> **Status:** not started. Waits for a project that needs it, and for GompeiDetect's objects. Design: [Solvers](../SOLVERS.md#objects).

## Goal

Where an object is on the field, from a box in an image.

## Tasks

1. **[library]** Floor projection for any lens and any camera angle, with a covariance that includes the box and the camera pose.
2. **[library]** Distance from a known size.
3. **[library]** Combining the two.
4. **[library]** Several views.
5. **[support]** Synthetic tests, and a tape-measure check with real game pieces.

## Exit criteria

- [ ] Hand-worked cases pass with a pitched and rolled camera.
- [ ] Real game pieces between 1 and 4 m are placed within what the covariance claims.
- [ ] Near the horizon it refuses, or is very uncertain.
