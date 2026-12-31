# D3: `gompeicv::lens`, `::detector` and `::solver`

**Status:** accepted, 2026-12-31

## Decision

| Was | Now, in prose | Namespace and CMake target | Folder |
|---|---|---|---|
| GompeiLens | Lens | `gompeicv::lens` | `libs/lens` |
| GompeiDetect | Detector | `gompeicv::detector` | `libs/detector` |
| GompeiSolve | Solver | `gompeicv::solver` | `libs/solver` |

- Headers follow the namespace: `gompeicv/lens/lens.hpp`.
- **Parts of a library** add to its name: `gompeicv::solver_core`, `gompeicv::detector_tags_napa`.
- `gompeicv::solver` links every part of the solver. **`gompeicv::detector` never links an engine,** because one of them is GPL.

## Why

- The names show that they belong together, and one prefix is easier to remember than three.
- Nothing outside this repo used the old names yet.

## Not chosen

- **Keeping the old names:** they didn't depend on the repo's name, but read as three unrelated projects.
- **`edu::wpi::team190::...`, like GompeiLib's Java package:** Java needs names nobody else in the world has. C++ usually has one short namespace. Java bindings would still use `edu.wpi.team190`.

## Consequences

- If the libraries move into GompeiVision, they either keep `gompeicv` or every project using them has to change.
