# D4: The server is separate, and local-only by default

**Status:** accepted, recorded 2026-12-28

## Decision

For a camera on another machine, or calibrating from a browser, there's an optional server. It's a separate program that runs only when someone starts it, and it accepts connections only from its own computer unless told otherwise.

## Why

- Most calibrations happen with the camera plugged into the computer in use, and need no server.
- A camera shouldn't become visible on a school or event network because someone installed an app.

## Not chosen

- **A background service:** always running, for something used a few times a season.
- **Open to the network by default:** easier for remote cameras, but exposes them without anyone choosing to.

## Consequences

- Using a remote camera takes an extra step, which the docs and the server's own output need to explain.
- Listening only locally doesn't keep out web pages on the same computer, so the server also checks where requests come from ([Safety](../INTEGRATION.md#safety)).
