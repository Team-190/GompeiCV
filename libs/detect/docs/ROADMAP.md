# Roadmap

> **Status:** Stage 0 is in progress: the build and CI are written, and the image view is next. A stage is done when its exit criteria are met **and** its tests run in CI.

| Stage | Name | Builds | Depends on |
|---|---|---|---|
| [0](stages/STAGE-0-foundation.md) | Foundation | Build, CI, image view | none |
| [1](stages/STAGE-1-tags.md) | Tags | Tag interface, shared tests, three engines | Stage 0 |
| [2](stages/STAGE-2-benchmark.md) | Benchmark | Synthetic and recorded sets, scores, first results | Stage 1 |
| [3](stages/STAGE-3-adoption.md) | Adoption | Ground Truth and GompeiVision use it for tags | Stage 2 |
| [4](stages/STAGE-4-objects-onnx.md) | Objects | Model descriptions, shared steps, ONNX Runtime | Stage 0, and a project that needs it |
| [5](stages/STAGE-5-objects-rknn.md) | Objects on the Orange Pi 5 | RKNN backend | Stage 4, and a project that needs it |

**When to start:** after GompeiLens' Stage 1, unless detection speed on the Raspberry Pi 5 holds Ground Truth up first.

Objects come last because nothing uses them yet. Ground Truth plans them for its own Stage 2, and GompeiVision only does tags.

## Who does what

Proposed, the same as in GompeiLens:

- **[library]** C++ library code. The team writes it by hand, so the tasks are steps in the order to code them.
- **[support]** Tests, build, CI and packaging, which can be handed to Claude.

## Open questions by stage

| Settle before | Question |
|---|---|
| Stage 1's engines | Which way up each engine thinks a tag is ([Tags](TAGS.md#conventions)) |
| Stage 3 | GompeiField's licence, if NAPA wins ([Integration](INTEGRATION.md#gompeifields-ground-truth)) |
| Stage 4 | Which model family, given the licences ([Objects](OBJECTS.md#open-questions)) |
| Stage 5 | Whether the RKNN runtime can be shipped with GompeiVision ([Objects](OBJECTS.md#open-questions)) |

Each answer gets a [decision record](decisions/README.md).

## Proposed layout

Build files, scripts and CI are shared, at the top of the repo.

```
libs/detect/
├── include/gompeidetect/   # public headers
├── src/
│   ├── tags/               # one file per engine (Stage 1)
│   └── objects/            # shared steps and backends (Stage 4)
├── tests/
├── benchmark/              # the program and its scoring (Stage 2)
├── schemas/                # model description (Stage 4)
└── docs/
```
