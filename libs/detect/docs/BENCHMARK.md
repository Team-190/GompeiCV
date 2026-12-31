# Benchmark

> **Status:** design draft, no code yet. Built in [Stage 2](stages/STAGE-2-benchmark.md).

A command-line program that runs every engine that was built on the same pictures and writes one table. It's how we choose an engine and its settings, and it's worth as much as the common interface: nearly all the published numbers come from an engine's own author.

## What's measured

| Measure | Notes |
|---|---|
| Time per image | Median and 95th percentile, after a warm-up, with the thread count stated |
| Tags found | Out of the tags that are really there, grouped by size in the image |
| Wrong tags | Ids that aren't in the picture. One wrong id can hurt more than many missed ones |
| Corner error | Typical and worst corner, in pixels |
| Corner pull | Average movement towards the tag's centre. Shows a steady error that corner error alone hides |

Every table says which hardware, engine versions, settings and GompeiDetect version made it. **Time and tags found are always shown together,** since every engine can be made faster by missing small tags.

## Pictures

| Set | True answer | Good for |
|---|---|---|
| **Synthetic** | Known exactly | Corner error, tags found against size, angle, blur, noise and exposure |
| **Recorded matches and practice** | None | Speed, and whether results hold up on real lighting and motion |

Without a true answer, recorded sets can still be scored by how well corners fit one camera pose with GompeiLens and a known tag layout. That mixes in calibration and layout errors, so it can only compare engines on the same recording.

Ground Truth already draws synthetic scenes for its own tests. Start from that code.

## Hardware

- **Raspberry Pi 5:** Ground Truth's camera nodes. Two 1280×800 cameras at 30 fps each.
- **Orange Pi 5:** GompeiVision.
- **A desktop,** for development and the hub.

## Picking an engine

For each project, on its own board and pictures:

1. Rule out engines with more wrong ids than the project can filter.
2. Rule out engines with a steady corner pull we can't remove.
3. Of the rest, take the one that finds the most tags within the time available per frame.

Write the result down as a decision record in that project, with the table.

## Reported so far, not measured by us

| Test | NAPA | UMich AprilTag | Notes |
|---|---|---|---|
| Spectrum's match replay, Jetson Orin Nano, 1280×800 | 0.48 ms, 34,625 sightings | 17.2 ms, 38,916 sightings | AprilTag at decimate 2 |
| The same, NAPA set to 16 px | 2.38 ms, 44,954 sightings | | |
| HeliOS' test, Pi-5-class core, 1280×800 | 1.14 ms | 44.7 ms | By a vendor, on NAPA's own drawn pictures |

Sources are in the [engine survey](ENGINE-SURVEY.md#napa).
