# Stage 4: C interface and desktop app

> **Status:** not started. Needs Stages 2 and 3. Design: [Integration](../INTEGRATION.md#c-interface).

## Goal

Someone who has never calibrated a camera installs the app, follows the outline on the screen, and saves a good calibration.

## Deliverables

- The C interface over the session and capture
- The Flutter calibration widget, and its FFI connection
- The desktop app for Windows and Linux
- Packages for both

## Tasks

1. **[library]** The C header: handles, status codes, who frees what, snapshots and images.
2. **[library]** Its implementation, catching every exception, with tests written in C.
3. **[app]** The connection class, a fake one for tests, and the FFI one.
4. **[app]** The widget: live picture with the suggested outline, accepted pictures, √EME against the target, and plain reasons for rejected pictures.
5. **[app]** The app: choose a camera, mode and board, calibrate, then save. Also calibrate from a folder, and print a board.
6. **[support]** Build the shared library with the app, include the OpenCV libraries, and pin Flutter in `versions.json`.
7. **[support]** Flutter jobs in CI, and packages: `.deb` and MSI proposed, as in GompeiField.
8. Watch someone new use it, and fix what confused them.

## Tests that must exist

The C interface and widget rows in [Testing and CI](../TESTING-AND-CI.md#unit-tests), a session from Dart through FFI with playback, and package installs on clean machines.

## Exit criteria

- [ ] Someone who didn't build it calibrates a camera using only what's on the screen.
- [ ] The app installs and starts on clean Ubuntu 26.04 and Windows machines.
- [ ] The app opens no network ports.
- [ ] The live picture stays smooth while a fit runs.
