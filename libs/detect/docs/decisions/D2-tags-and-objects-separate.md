# D2: Tags and objects share a repo, not a type

**Status:** accepted, 2026-12-31

## Decision

Tag and object detection have separate targets, interfaces and result types. They share the image view, the build and the benchmark.

## Why

- A tag's corners are exact points for a pose solve. A box's corners aren't points on the object. With separate types, mixing them up doesn't compile.
- They're set up differently: tags need an engine and settings, objects need a model file.
- Images, pinned versions, recordings and timing are the same work for both.

## Not chosen

- **One `Detection` type and interface:** most fields would be empty for one kind or the other.
- **Two repos:** the shared parts would be written twice.

## Consequences

- A project that only needs tags never builds the object code's dependencies.
