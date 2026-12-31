# D3: Each engine is an optional target with its own settings

**Status:** accepted, 2026-12-31

## Decision

Every tag engine and object backend is its own CMake target behind a build option. Each has its own settings struct and its own function that creates a detector.

## Why

- A project carries only the dependencies and licences of the engines it uses.
- Settings with the same name mean different things in different engines. A shared struct would hide that.

## Not chosen

- **One function that creates any engine by name:** it has to know every engine, so it would link them all or fill up with build conditions.
- **Plugins loaded while running:** more to package and more ways to fail, for a handful of engines known in advance.

## Consequences

- A project offering a choice writes its own short `switch`.
- CI has to build with engines off as well as on.
