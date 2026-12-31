# D2: BSD, with GPL engines as an option

**Status:** accepted, 2026-12-31

## Decision

The libraries are BSD 3-Clause. GPL code is only ever an optional download in its own target, off by default. A program's licence is worked out from what it links ([Licensing](../LICENSING.md)).

## Why

- Other projects can use one library without taking on the GPL.
- Robot code often links vendors' closed-source libraries, which can't be distributed together with GPL code.
- BSD can become GPL later. The other way needs every contributor to agree.

## Not chosen

- **GPL for everything:** simpler with NAPA on, but it decides the licence of every program that uses even the lens models.

## Consequences

- Every dependency has to declare its licence, or programs using it don't configure.
- A GPL build needs its complete source published with it.
