# D7: Solve here, track and decide in the projects

**Status:** proposed, 2026-12-31. [D8](D8-no-robot-filter.md) removes the robot filter exception.

## Decision

GompeiSolve answers "given these measurements, where is it and how sure are we?". Identity, matching between frames, and acting on the answer stay in the projects. The one exception is the robot filter, which follows a single robot whose identity is known.

## Why

- Ground Truth's tracker deals with team numbers, OCR and hidden robots. None of that is shared with the robot.
- Rules such as "a camera that moved more than 10 cm needs a person" are the product's decision.
- Solvers without memory are easy to test and to replay from logs.

## Not chosen

- **A general tracker here:** only one project would use it.

## Consequences

- Ground Truth keeps its tracker and re-localization rules, and calls us for the solves.
- If GompeiVision ever tracks objects too, look at this again.
