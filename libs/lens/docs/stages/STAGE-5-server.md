# Stage 5: server and GompeiField

> **Status:** not started. Needs Stage 4. Design: [Server](../INTEGRATION.md#server), [GompeiField](../INTEGRATION.md#gompeifield).

## Goal

Calibrate a camera attached to another machine, from the app, a browser or GompeiField's dashboard, with the same screen.

## Deliverables

- The server program and a description of its messages
- The HTTP and WebSocket connection for the widget, and a web build
- The GompeiField connection, with the changes it needs in that repo
- The change GompeiVision needs for fisheye, if it's wanted

## Tasks

1. **[support]** Write the message description first, then the server over the session.
2. **[support]** Its safety rules: local-only by default, `Host` and `Origin` checks, a password for other addresses, and size limits.
3. **[app]** The remote connection, reconnecting and asking for a snapshot.
4. **[app]** The web build, with no FFI in the shared code.
5. Settle in GompeiField whether its dashboard includes the widget, with a decision record there.
6. **[app]** The GompeiField connection through the hub, and Ground Truth's `calibrate-intrinsics` action using a GompeiLens session.
7. Add a lens model name and fisheye support to GompeiVision, if wanted. Then let the export write fisheye.
8. **[support]** Package the server separately from the app.

## Tests that must exist

The server row in [Testing and CI](../TESTING-AND-CI.md#unit-tests), and a guided session over the network that gives the same result as in C++.

## Exit criteria

- [ ] A camera on another machine is calibrated from the app and from a browser.
- [ ] By default the server can't be reached from another machine, or used by another site open in a browser.
- [ ] Losing the connection part way through loses no pictures.
- [ ] A Ground Truth camera is calibrated from GompeiField's dashboard.
