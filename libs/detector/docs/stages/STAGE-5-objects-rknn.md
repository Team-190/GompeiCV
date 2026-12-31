# Stage 5: objects on the Orange Pi 5

> **Status:** not started. Starts when GompeiVision needs game pieces. Design: [Objects](../OBJECTS.md#backends).

## Goal

The same object detection on the Orange Pi 5's NPU.

## Tasks

1. Settle whether the RKNN runtime can be shipped with GompeiVision.
2. **[support]** Pin the runtime, and write down how to convert a model.
3. **[library]** The RKNN backend.
4. **[library]** Decoding for 8-bit outputs, if the converted model needs it.
5. **[support]** Benchmark tags and objects running at once on the board.

## Exit criteria

- [ ] Close to the ONNX Runtime CPU result for the same model, within a stated limit.
- [ ] Tag detection doesn't slow down noticeably while the NPU is busy.
