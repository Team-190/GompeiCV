# Stage 0: foundation

> **Status:** in progress. Design: [Architecture](../ARCHITECTURE.md).

## Goal

A repo that builds and tests on every platform, and the image type everything else takes.

## Tasks

1. ✅ **[support]** Build, presets, lint and coverage scripts, and CI, taken from GompeiLens.
2. **[support]** Get CI passing, now as part of [GompeiCV](../../../../docs/decisions/D1-one-repo.md).
3. **[library]** `include/gompeidetect/image.hpp`: a view with a pointer, width, height, bytes per row and format ([Images](../ARCHITECTURE.md#images)).
4. **[support]** Its tests.

## Exit criteria

- [ ] CI passes on Ubuntu (x86-64 and ARM) and Windows.
- [ ] An image view can describe a cropped `cv::Mat` without copying it.
