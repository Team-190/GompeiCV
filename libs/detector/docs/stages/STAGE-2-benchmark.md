# Stage 2: benchmark

> **Status:** not started. Design: [Benchmark](../BENCHMARK.md).

## Goal

Our own numbers for every engine, on the boards we use.

## Tasks

1. **[library]** Scoring: match detections to true tags, then count found, missed and wrong, and measure corner error and pull.
2. **[support]** Tests for the scoring from hand-worked cases.
3. **[support]** The synthetic set: size, angle, blur, noise and exposure, with fixed seeds.
4. **[support]** The program: timing, engine and settings selection, and a table with the hardware and versions.
5. **[support]** Playback of recorded pictures. Collect recordings from practice and matches.
6. Run it on a Raspberry Pi 5, an Orange Pi 5 and a desktop, and add the tables to the docs.

## Exit criteria

- [ ] One command gives the full table on each board.
- [ ] Running it twice on one board finds the same tags, and times within 10% (estimate).
- [ ] We know whether NAPA's reported speed and accuracy hold on our boards and recordings.
