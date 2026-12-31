# Stage 4: objects with ONNX Runtime

> **Status:** not started. Starts when Ground Truth reaches its Stage 2, or GompeiVision needs game pieces. Design: [Objects](../OBJECTS.md).

## Goal

Run an object model on the hub, with everything except running the network shared between backends.

## Tasks

1. Choose the first model family and write a decision record.
2. **[support]** The model description's schema, and loading it.
3. **[library]** Resizing to the model's input, and moving boxes back.
4. **[library]** The output decoder for the chosen family.
5. **[library]** Overlap removal.
6. **[support]** Pin ONNX Runtime, with its GPU parts as options.
7. **[library]** The ONNX Runtime backend.
8. **[support]** Tests for each step, a tiny model for CI, and object scores in the benchmark.

## Exit criteria

- [ ] The same boxes as the model's own reference code, within a stated limit.
- [ ] Works on the CPU in CI, and by hand on an NVIDIA GPU and with DirectML.
- [ ] Asking for a GPU that isn't there fails with a reason.
