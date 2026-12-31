# Lens models

> **Status:** projection, its Jacobian and undistortion are written. Built in [Stage 0](stages/STAGE-0-lens-models.md). Claims about OpenCV were checked against the pinned 4.10.0 headers, and by running the library where noted.

A lens model turns a 3D point in front of the camera into a pixel. Calibration, guided capture and undistortion all go through the one described here, and nothing else in the library knows which model is in use ([D2](decisions/D2-one-lens-interface.md)).

## Conventions

- **Camera frame:** OpenCV's. x right and y down in the image, z out of the lens.
- **Pixels:** whole numbers are pixel centres. The top-left pixel's centre is (0, 0), so an image `w` pixels wide covers -0.5 to `w` - 0.5, and its middle is (`w` - 1) / 2.
- **Lengths** are in metres, **angles** in radians.
- **Board poses** are board → camera, as in OpenCV: a rotation vector, then a translation.

## Intrinsics

`fx`, `fy`, `cx` and `cy` in pixels, plus one set of distortion coefficients:

```cpp
std::variant<OpenCVDistortion, FisheyeDistortion>
```

| Model | Coefficients, in OpenCV's order | Count |
|---|---|---|
| OpenCV | k1, k2, p1, p2, k3, k4, k5, k6, s1, s2, s3, s4, τx, τy | 14 |
| Fisheye | k1, k2, k3, k4 | 4 |

The OpenCV model always stores 14. A simpler version of it has zeros in the coefficients it doesn't use, and `k3` comes *after* `p1, p2`, which is easy to get wrong.

### OpenCV

With `a = x/z`, `b = y/z` and `r² = a² + b²`, the coefficients add up in groups:

- **Radial** (k1, k2, k3), over a second polynomial (k4, k5, k6) for the *rational* model.
- **Tangential** (p1, p2), for a lens that isn't square to the sensor.
- **Thin prism** (s1–s4).
- **Tilt** (τx, τy), for a sensor deliberately tilted behind the lens.

### Fisheye

Distortion depends on the angle from the lens axis, `θ = atan(r)`:

```
θd = θ (1 + k1 θ² + k2 θ⁴ + k3 θ⁶ + k4 θ⁸)
x' = (θd / r) a      y' = (θd / r) b
```

- At `r = 0` the ratio `θd / r` has to be replaced by its limit, 1.
- OpenCV also has a skew value. We keep it at zero and don't expose it.
- It starts from `x/z`, so it can't describe a point 90° or more off the axis. Lenses seeing 180° or more aren't supported.

### Splined (planned)

> Not written yet. Built in [Stage 6](stages/STAGE-6-splined-model.md); why is in [D8](decisions/D8-splined-lens-model.md).

It starts from an ideal stereographic projection and adds a correction read off two smooth surfaces. For a point `p = (x, y, z)` in the camera's frame:

```
u = 2 (x, y) / (|p| + z)
pixel = (fx (ux + Δux(u)) + cx,  fy (uy + Δuy(u)) + cy)
```

- This `u` is the same as [mrcal's](https://mrcal.secretsauce.net/lensmodels.html) `2 tan(θ/2)` along `(x, y)`, but has no special case on the axis.
- `Δux` and `Δuy` are cubic B-spline surfaces, each with `Nx × Ny` evenly spaced control values. The coefficients are those `2 Nx Ny` values.
- A point uses only the 4 × 4 control values around it on each surface, so 32 in all. Its other control value columns in the Jacobian are zero.

**Grid.** A cubic needs one control value past each edge, so `Nx × Ny` gives `(Nx − 3) × (Ny − 3)` usable cells. The horizontal field of view sets the spacing, and the cells are square in `u`:

```
spacing = 4 tan(fov_x / 4) / (Nx − 3)
```

`Ny` has to be large enough to cover the image's height. For 1280 × 800, `Nx = 16` gives 13 cells across, which needs at least 8.1 down, so `Ny = 12`. That's 384 control values, and is the starting guess. The spacing and edges here are our own choice: mrcal's documentation doesn't give its formula, so the two sets of values aren't interchangeable.

The formula could go past 90° off the axis, but `project` and `unproject` can't, so the limit is the same as for fisheye.

## Projection

Input: intrinsics, a board pose and 3D points. Output for each point: a pixel, or nothing if the point isn't in front of the camera, and optionally the Jacobian.

**Points behind the camera must be rejected by us.** Neither OpenCV function does it. With `fx = fy = 800`, `cx = 640`, `cy = 400`, the point (0.1, 0.1, -2) projects to (600, 360) with the OpenCV model and to about (600.07, 360.07) with fisheye. Both look like ordinary pixels.

A pixel can still be outside the image. The lens model doesn't know the image size, so callers check that.

Far outside the calibrated area a distortion polynomial can also fold back, so that a point well outside the view lands inside the image. Guided capture projects imagined boards, so it needs to guard against that. How is an [open question](#open-questions).

## Jacobian

Two rows per point (x, then y), and one column per parameter. OpenCV's two functions order their columns differently:

| | Columns, in order | Total |
|---|---|---|
| `cv::projectPoints` | rotation 3, translation 3, focal 2, centre 2, distortion 14 | 24 |
| `cv::fisheye::projectPoints` | focal 2, centre 2, distortion 4, rotation 3, translation 3, skew 1 | 15 |

Both orders were checked by comparing every column we use with a numerical derivative. The largest difference was under 1e-7.

`lens.cpp` returns one order for both: **focal, centre, distortion, rotation, translation**, with skew dropped ([D5](decisions/D5-jacobian-order.md)). That puts the intrinsics (`Jc`) and the board pose (`Je`) in two solid blocks, which is how [guided capture](CALIBRATION.md#guided-capture) uses them.

The number of distortion columns depends on the model, so callers ask how many intrinsics there are rather than assuming.

## Undistortion

The other direction, pixel → viewing ray, has no closed form in either model, so OpenCV iterates (`cv::undistortPoints`, `cv::fisheye::undistortPoints`). Ours wraps those, and is called `unproject`. It returns nothing for a pixel that does not converge, instead of a wrong ray. The check: project the ray again, which must land within 1e-6 px of the pixel.

## Where the code goes

| File | Holds |
|---|---|
| `include/gompeilens/lens/intrinsics.hpp` | The intrinsics and both distortion types |
| `include/gompeilens/lens/lens.hpp` | Projection, Jacobian and undistortion, in Eigen types |
| `include/gompeilens/lens/lens_model.hpp` | Which coefficients a fit can change |
| `src/lens/lens.cpp` | The only file that looks at which model is in use |
| `src/opencv/opencv.hpp`, `src/opencv/opencv.cpp` | Conversions between our types and OpenCV's, private to the library |
| `tests/lens/lens_test.cpp`, `tests/lens/projection_test.cpp`, `tests/lens/jacobian_test.cpp`, `tests/lens/unprojection_test.cpp` | The tests in [Testing and CI](TESTING-AND-CI.md#unit-tests) |

## Open questions

- What the splined model does outside its grid. mrcal carries on with the nearest cell's surface, which keeps the fit smooth but isn't reliable there.
- How to detect that a point is past where the distortion folds back: a largest valid angle per calibration, or checking that the mapping still grows outward?
