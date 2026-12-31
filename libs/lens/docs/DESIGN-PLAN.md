# GompeiLens: design docs plan

> This is the plan these docs were written from, kept as a record. Where it differs from the other docs under `docs/`, those docs win.

Write a docs set for GompeiLens laid out like GompeiField's: a short README, deep dives under `docs/`, one file per stage and per decision, each with a status banner. Docs only, no code. Nothing gets committed.

## Files to write
- `README.md`: trim to what it is, status, build, use and a doc map. The detailed plan moves into the docs below.
- `docs/ARCHITECTURE.md`: goals, how the parts fit (library, C interface, Flutter widget, app, server), the calibration session and its states, threads, platform differences, failure handling.
- `docs/LENS-MODELS.md`: both models, whole-number pixels at pixel centres, the fixed Jacobian column order against OpenCV's two orders, points behind the camera, undistortion.
- `docs/CALIBRATION.md`: ChArUco detection, the fit, uncertainty, guided capture (lowest expected mapping error, with formulas and papers), model choice on held-out pictures, when to stop, accuracy targets marked as estimates.
- `docs/CAPTURE.md`: camera interface, Linux and Windows backends, formats, exposure, timestamps, unplugged cameras.
- `docs/INTEGRATION.md`: C++ API, C interface for Dart, server HTTP/WebSocket messages, saved calibration format, and what GompeiField and GompeiVision each need to change.
- `docs/TESTING-AND-CI.md`: current CI, unit tests per component, synthetic board images with known intrinsics, recorded pictures, accuracy thresholds, Windows and Ubuntu.
- `docs/ROADMAP.md`: stage list, dependencies, proposed repo layout.
- `docs/stages/`: goal, deliverables, tasks, required tests and exit criteria for each stage:
  - `STAGE-0` lens models
  - `STAGE-1` board detection and calibration from saved pictures
  - `STAGE-2` guided capture and automatic model choice
  - `STAGE-3` live camera capture
  - `STAGE-4` C interface, calibration widget and desktop app
  - `STAGE-5` optional server and the GompeiField dashboard connection
- `docs/decisions/`: an index plus records for choices already made: D1 one library with no networking, D2 both lens models behind one interface, D3 app calls the library through FFI, D4 separate server, local connections only by default.
- `docs/DESIGN-PLAN.md`: this plan, kept as a record.

## Gaps the docs will list as open questions
- **ARM:** `versions.json` pins OpenCV for x86-64 only, but GompeiVision's development board is an Orange Pi 5. Does GompeiLens need to run there?
- **Fisheye in GompeiVision:** it takes a camera matrix and distortion coefficients with no model name, so fisheye results need a change there.
- **Still to choose:** saved file format, capture backends, and whether the fit uses OpenCV's solver or our own. I'll write up options and a recommendation, not a settled decision.

## Order and checks
1. Lens models, calibration and architecture first, then capture, integration and testing, then roadmap, stages and decisions, and the README last.
2. Check that every relative link works, every component has tests listed, and OpenCV and paper claims have a source or are marked open.
3. Library tasks in the stage docs are written as steps for you to code. Build, CI, server and packaging tasks are marked as ones I can do.

## For you to confirm
- Is the stage order right, especially camera capture after guided capture?
- Is this many files right? The smaller option folds capture and integration into the architecture doc.
