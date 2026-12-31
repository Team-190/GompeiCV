# Decision records

One short file per decision: what we decided, why, and what we didn't pick. When a decision changes, add a new record that replaces the old one rather than editing history.

| # | Decision | Status |
|---|---|---|
| [D1](D1-one-library.md) | One library, with no networking | Accepted, recorded 2026-12-28 |
| [D2](D2-one-lens-interface.md) | Both lens models behind one interface | Accepted, recorded 2026-12-28 |
| [D3](D3-app-uses-ffi.md) | The desktop app calls the library through FFI | Accepted, recorded 2026-12-28 |
| [D4](D4-separate-local-server.md) | The server is separate, and local-only by default | Accepted, recorded 2026-12-28 |
| [D5](D5-jacobian-order.md) | Jacobian columns: intrinsics first | Accepted 2026-12-28 |
| [D6](D6-solver-interface.md) | One solver interface, for OpenCV's solvers and our own | Accepted 2026-12-28 |
| [D7](D7-arm-support.md) | x86-64 and 64-bit ARM Linux | Accepted 2026-12-28 |
| [D8](D8-splined-lens-model.md) | A splined lens model, fitted by our own solver | Accepted 2026-12-31 |

Questions still open are listed in the [roadmap](../ROADMAP.md#open-questions-by-stage).
