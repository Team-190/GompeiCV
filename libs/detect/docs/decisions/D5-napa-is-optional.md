# D5: NAPA is supported, but off by default

**Status:** accepted, 2026-12-31

## Decision

NAPA gets an engine from the start, in its own target, behind an option that's off by default. GompeiDetect itself stays BSD 3-Clause.

## Why

- Its reported speed would settle whether a Raspberry Pi 5 can handle two cameras, so it's worth testing early.
- It's GPL-3.0-only. A program that includes it has to be distributed under the GPL, and that should never happen by accident.
- It was first announced in November 2026 and has one author, so nothing should depend on it alone.

## Not chosen

- **Making it the default:** see the licence and its age.
- **Leaving it out:** we'd be ignoring the fastest reported option for our boards.
- **Buying its commercial licence:** offered by the author. Worth asking about only if it wins the benchmark and the GPL is a problem.

## Consequences

- GompeiVision can use it, since it's already GPLv3.
- GompeiField has to settle its own licence first.
- AprilTag and OpenCV must stay working alternatives.
