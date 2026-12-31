# D6: Object backends only run the model

**Status:** accepted, 2026-12-31

## Decision

Resizing, decoding the output, removing overlaps and moving boxes back are shared code. A backend loads a model and runs it. The model's description says which of those steps the model already does itself.

## Why

- One set of tests covers every backend, and it runs in CI without an accelerator.
- The same model behaves nearly the same on the hub and on a robot.
- Backends stay small, which matters because CI can't run them all.

## Not chosen

- **Each backend does everything,** as PhotonVision's native code does with decoding and overlap removal: the same steps would be written and tested once per backend.

## Consequences

- A backend has to describe its output's shape and number type, 8-bit ones included.
- An accelerator's own faster version of a step goes unused unless it's part of the model.
