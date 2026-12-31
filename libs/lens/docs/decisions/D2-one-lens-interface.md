# D2: Both lens models behind one interface

**Status:** accepted, recorded 2026-12-28

## Decision

The library supports OpenCV's model with up to 14 coefficients, and fisheye with 4. The intrinsics hold a `std::variant` of the two. Only `lens.cpp` looks at which one it is, and its Jacobian has one column order for both.

## Why

- The cameras we use range from narrow to very wide lenses, and one model doesn't suit them all.
- Fitting, uncertainty and guidance get written once.
- OpenCV's two projection functions order their Jacobian columns differently. Handling that in one place means it can only be wrong in one place, where a test covers it.
- With a variant, a fisheye calibration can't be mistaken for an OpenCV one, as it can with a plain list of numbers.

## Not chosen

- **Only OpenCV's model:** poor for very wide lenses.
- **A base class with virtual functions:** intrinsics are plain values that get copied, compared and saved, which a variant suits better. The set of models is small and fixed.

## Consequences

- The number of intrinsics depends on the model, so code asks for it.
- A saved calibration must name its model.
- Another model means changing the variant, `lens.cpp`, the saved format and the candidates for model choice.
