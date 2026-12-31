# D3: The desktop app calls the library through FFI

**Status:** accepted, recorded 2026-12-28

## Decision

The Flutter desktop app loads the library into its own process and calls it through a C interface with Dart FFI. It doesn't start or need a server.

## Why

- One program to install and start, with no ports, firewall prompts or second process to look after.
- Live pictures don't get compressed and sent over a socket to the same computer.

## Not chosen

- **The app always talks to a local server:** only one kind of connection to write, but every user pays for it with a second process.
- **A C++ GUI:** couldn't be shared with GompeiField's Flutter dashboard or a browser.

## Consequences

- The library needs a C interface, with careful rules about memory and threads.
- A crash in the library takes the app with it.
- The calibration widget has to work with more than one kind of connection, since browsers have no FFI.
