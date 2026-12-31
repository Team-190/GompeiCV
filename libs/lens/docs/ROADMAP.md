# Roadmap

> **Status:** Stage 0 is done. Stage 1 is in progress. A stage is done when its exit criteria are met **and** its tests run in CI.

| Stage | Name | Builds | Depends on |
|---|---|---|---|
| [0](stages/STAGE-0-lens-models.md) | Lens models | Intrinsics, projection, Jacobian, undistortion | none |
| [1](stages/STAGE-1-calibration.md) | Calibration from saved pictures | Board detection, fit, uncertainty, saved format | Stage 0 |
| [2](stages/STAGE-2-guided-capture.md) | Guided capture and model choice | Next pose, model choice, session | Stage 1 |
| [3](stages/STAGE-3-capture.md) | Camera capture | Camera interface, Linux and Windows backends, playback | none, but its session test needs Stage 2 |
| [4](stages/STAGE-4-app.md) | Desktop app | C interface, calibration widget, app, packages | Stages 2 and 3 |
| [5](stages/STAGE-5-server.md) | Server and GompeiField | Server, browser use, GompeiField dashboard connection | Stage 4 |
| [6](stages/STAGE-6-splined-model.md) | Splined lens model | A model for lenses no formula fits, and its fit | Stages 1 and 2 |

Ground Truth can use the lens models after Stage 0 and calibrate from pictures after Stage 1, without waiting for the app.

Capture comes after guided capture because the guidance can be built and tested against a simulated camera, and capture is the part that differs most between platforms. It can be done earlier, or alongside Stages 1 and 2.

The splined model is last in the list, but can be done any time after Stage 2. It needs our own solver, and model choice to say when it's worth using.

## Who does what

Tasks in the stage docs are marked:

- **[library]** C++ library code. The team writes it by hand, so the tasks are steps in the order to code them.
- **[support]** Build, CI, server and packaging work, which can be handed to Claude.
- **[app]** Flutter code. Claude writes it and the team reviews.

## Open questions by stage

| Settle before | Question |
|---|---|
| Stage 1's saved format | [File format](INTEGRATION.md#saved-calibrations) |
| Stage 3 | [Capture backends](CAPTURE.md#backends) |
| Stage 5 | [Fisheye in GompeiVision](INTEGRATION.md#gompeivision), and [the widget in GompeiField's dashboard](INTEGRATION.md#gompeifield) |

Each answer gets a [decision record](decisions/README.md).

## Proposed layout

Build files, scripts and CI are shared, at the top of the repo.

```
libs/lens/
├── README.md
├── include/gompeilens/    # public headers: lens/, solver/, uncertainty/
├── src/                   # library, in the same folders, with capture backends per platform (Stage 3)
├── tests/                 # tests, in the same folders. support/ has the helpers, and the synthetic board drawing (Stage 1)
├── schemas/               # saved calibration format (Stage 1)
├── flutter/
│   ├── calibration/       # the widget (Stage 4)
│   └── app/               # the desktop app (Stage 4)
├── server/                # optional server (Stage 5)
├── packaging/             # Stage 4
└── docs/
```

`include/gompeilens/`, `src/` and `tests/` mirror each other: `src/lens/lens.cpp` has its header in `include/gompeilens/lens/` and its tests in `tests/lens/`. Headers that only the library uses stay in `src/`, next to their code. Every include gives the path from `include/`, `src/` or `tests/`.
