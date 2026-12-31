# Roadmap

> **Status:** Stage 0 is written, but CI hasn't run on GitHub yet. Stage 1 has started: the closed-form solvers for a starting pose exist. A stage is done when its exit criteria are met **and** its tests run in CI.

| Stage | Name | Builds | Depends on |
|---|---|---|---|
| [0](stages/STAGE-0-foundation.md) | Foundation | Build, CI, basic types | GompeiLens Stage 0 (done) |
| [1](stages/STAGE-1-single-frame.md) | Single frame | Closed-form solvers, refinement, results, covariance | Stage 0 |
| [2](stages/STAGE-2-constraints.md) | Constraints and cameras | Floor, heading and multi-camera solves, benchmark, GompeiVision | Stage 1 |
| [4](stages/STAGE-4-objects.md) | Objects | Floor, size and multi-view positions | Stage 1, and a project that needs it |

**Stage 1 is enough for GompeiField's field solve to start,** since it only needs starting poses from here. Its robot solves need Stage 2.

**There's no Stage 3.** It was a robot filter, which we dropped ([D8](decisions/D8-no-robot-filter.md)).

**Mapping isn't here.** It's in GompeiField, with GTSAM ([D3](decisions/D3-no-gtsam-for-now.md)).

## Who does what

Proposed, the same as in GompeiLens:

- **[library]** C++ library code. The team writes it by hand, so the tasks are steps in the order to code them.
- **[support]** Tests, build, CI and packaging, which can be handed to Claude.

## Open questions by stage

| Settle before | Question |
|---|---|
| Stage 0 | The name. GompeiSolve is a placeholder |
| Stage 2 | How heading gets to GompeiVision, and on which clock ([Integration](INTEGRATION.md#gompeivision)) |
| Stage 2 | Where corners from GompeiVision's separate camera processes are gathered |

Each answer gets a [decision record](decisions/README.md).

## Proposed layout

Build files, scripts and CI are shared, at the top of the repo.

```
libs/solve/
├── include/gompeisolve/    # public headers, no OpenCV types
├── src/
│   ├── core/               # types, frames, covariance
│   ├── frame/              # closed-form wrappers, refinement (Stages 1 and 2)
│   └── objects/            # Stage 4
├── tests/
├── benchmark/              # Stage 2
└── docs/                   # exists
```
