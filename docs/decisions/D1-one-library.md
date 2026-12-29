# D1: One library, with no networking

**Status:** accepted, recorded 2026-12-28

## Decision

Lens models, calibration, guided capture and camera capture are one CMake target, `gompeilens::gompeilens`. It has no networking code. Calibration takes images or corners and never calls capture.

## Why

- Projects add one thing and get everything.
- Calibration can be run and tested on saved pictures, without a camera.
- GompeiField and GompeiVision already have their own networking, and shouldn't get a second kind from a library.

## Not chosen

- **Separate lens, calibration and capture libraries:** more targets and versions to keep in step, for a small library.
- **A library with the server built in:** every project would carry an HTTP library it doesn't use.

## Consequences

- A project that only projects points still builds and links all of it, capture's system libraries included.
- The server is a separate program ([D4](D4-separate-local-server.md)).
