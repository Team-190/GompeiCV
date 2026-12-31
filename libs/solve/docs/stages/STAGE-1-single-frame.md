# Stage 1: single frame

> **Status:** started. The result types (task 1) and the first closed-form solvers (task 3) are written. Design: [Solvers](../SOLVERS.md) and [Results](../RESULTS.md).

## Goal

A pose from one camera and one frame that's at least as good as what GompeiVision has, with an uncertainty that can be trusted.

## Tasks

1. **[library]** ✅ `result.hpp`: candidates, diagnostics and failure reasons.
2. **[support]** The [shared solver tests](../TESTING.md#tests-every-tag-solver-must-pass).
3. **[library]** ✅ IPPE square, IPPE and SQPnP wrappers, taking directions from GompeiLens' `unproject`.
4. **[library]** Refinement for a full pose: corner errors and derivatives, then the damped step, then stopping rules. Check the derivatives numerically before writing the loop.
5. **[library]** Robust loss.
6. **[library]** Covariance: corner noise first, then tag placement. Then `weakDirections`.
7. **[library]** Candidates: refine each start, merge equal ones, rank, ambiguity.
8. **[library]** Flip choosers, as separate functions.
9. **[library]** The other closed-form solvers, and RANSAC.
10. **[library]** Leave-one-tag-out rejection.

## Exit criteria

- [ ] Every solver passes the shared tests, on both lens models.
- [ ] NEES is within 20% of its ideal value on synthetic scenes: two and four tags from 1 to 4 m, four tags at 6 m, one tag turned 45° up to 3 m, and one turned 20° up to 2 m.
- [ ] Where one tag [can't do that](../RESULTS.md#when-it-cant-be-trusted), `covarianceTrusted` is false.
- [ ] Refinement is never more than 2% worse on average than the closed form it started from, comparing the candidates nearest the truth.
