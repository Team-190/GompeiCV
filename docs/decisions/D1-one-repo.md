# D1: Three libraries in one repo, apart from GompeiVision

**Status:** accepted, 2026-12-31. The libraries have been renamed since ([D3](D3-names.md))

## Decision

GompeiDetect, GompeiLens and GompeiSolve share this repo, one version and one CI. Each stays a separate library that can be used alone. The repo isn't part of GompeiVision.

## Why

- GompeiLens' headers moved while GompeiSolve was pinned to an older commit, so GompeiSolve would have broken at its next update. Here that's one commit, tested together.
- Their CI, presets, scripts and lint settings were copies of each other.
- One commit gives versions of all three that work together, so there's no table of which goes with which.

## Not chosen

- **Three repos:** the problems above.
- **Inside GompeiVision:** GompeiField would depend on a robot program to get a lens model, and libraries and program would share releases. GompeiVision's history is also about 9 GB, from old packages.
- **One library:** everyone would carry OpenCV and the detection engines, whatever they use.

## Consequences

- GompeiVision and GompeiField each pin a commit, and don't need the same one.
- `scripts/check_embedding.sh` uses each library alone in CI, since building them side by side would hide a missing dependency.
- All three get a new version when any of them changes.
- **It may move into GompeiVision later,** for example if there ends up being only one version of that program. `libs/` would move as it is, since each library is already used by its own folder. Projects would change the address they download from.
