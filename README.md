# GompeiCV

**Computer vision libraries for FRC, built by FRC Team 190, Gompei and the H.E.R.D.**

> **Status:** early. The lens models, calibration fit and three pose solvers work. There's no camera or detection code yet.

Three C++ libraries that turn a camera's pictures into poses. They live together so they're built, tested and released together, but a project can use any of them alone.

| Library | Turns | Into | Needs |
|---|---|---|---|
| [**Detector**](libs/detector/README.md) | An image | Tag corners and object boxes | Only the engines you turn on |
| [**Lens**](libs/lens/README.md) | Pixels | Directions, and back, with camera calibration | Eigen, OpenCV |
| [**Solver**](libs/solver/README.md) | Corners, boxes, directions | Poses and uncertainty | Lens |

They're shared by GompeiField's Ground Truth, which tracks robots from cameras around the field, and GompeiVision, which tracks tags from cameras on the robot. For Team 190's Java robot library, see GompeiLib.

## Build

Needs CMake, Ninja and a C++20 compiler, at the versions in `versions.json`. `scripts/setup-ubuntu.sh` installs them on Ubuntu 26.04, and `scripts/setup-windows.ps1` checks them on Windows. CMake downloads Eigen, OpenCV and GoogleTest.

```bash
cmake --preset linux-debug        # or windows-msvc-debug
cmake --build --preset linux-debug
ctest --preset linux-debug
```

## Use one from another CMake project

Point `SOURCE_SUBDIR` at the library's folder. Only that library is built, with whatever it needs:

```cmake
include(FetchContent)
FetchContent_Declare(gompeicv_solver
  URL <archive of a commit>
  URL_HASH SHA256=<its hash>
  SOURCE_SUBDIR libs/solver)
FetchContent_MakeAvailable(gompeicv_solver)
target_link_libraries(my_target PRIVATE gompeicv::solver)
```

| Library | `SOURCE_SUBDIR` | Target, and namespace |
|---|---|---|
| Detector | `libs/detector` | `gompeicv::detector` |
| Lens | `libs/lens` | `gompeicv::lens` |
| Solver | `libs/solver` | `gompeicv::solver`, or one part of it: `gompeicv::solver_core`, `gompeicv::solver_frame` |

- **Headers** follow the namespace: `#include "gompeicv/lens/lens.hpp"`.
- **For several, declare each with the same commit.** They're only tested together at the same one.
- **Your project's Eigen and OpenCV are used** if it already defines `Eigen3::Eigen` or `opencv::calib3d`.
- **To work on both at once,** configure with `-DFETCHCONTENT_SOURCE_DIR_GOMPEICV_SOLVER=<path to this repo>`.
- **To put the right licences in your package,** see [Licensing](docs/LICENSING.md#in-your-project).

## Docs

Each library has its own, linked from its README. These cover all three:

| Doc | Covers |
|---|---|
| [Testing and CI](docs/TESTING-AND-CI.md) | CI, coverage, clang-tidy and the scripts |
| [Licensing](docs/LICENSING.md) | Our licence, dependencies' licences, and GPL engines |
| [Decisions](docs/decisions/README.md) | Decisions about the repo |

## License

[BSD 3-Clause](LICENSE). A program that includes the detector's optional NAPA engine has to be distributed under the GPL ([Licensing](docs/LICENSING.md#gpl-engines)).
