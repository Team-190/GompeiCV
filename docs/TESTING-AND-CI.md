# Testing and CI

What all three libraries share. What each one tests is in its own doc: [GompeiDetect](../libs/detect/docs/TESTING-AND-CI.md), [GompeiLens](../libs/lens/docs/TESTING-AND-CI.md) and [GompeiSolve](../libs/solve/docs/TESTING.md).

## CI

`.github/workflows/ci.yml` runs on every PR and on pushes to `main`:

| Job | Runs |
|---|---|
| `lint` | `clang-format`, `gersemi` (CMake format), `actionlint`, reasons for code left out of coverage, and the docs link check |
| `clang-tidy` | `scripts/tidy.sh` |
| `linux` | Build and test on x86-64 and 64-bit ARM ([D7](../libs/lens/docs/decisions/D7-arm-support.md)): debug, release, and debug with AddressSanitizer and UBSan |
| `embedding` | `scripts/check_embedding.sh`: uses the libraries from another project, each alone and in pairs, and checks that packages get the right [licences](LICENSING.md) |
| `coverage` | `scripts/coverage.sh`: every test again, counting lines, branches and conditions. Fails if any weren't run ([Coverage](#coverage)) |
| `windows` | Build and test with MSVC: debug and release |

Compiler warnings are errors in every preset. Tool and dependency versions come from `versions.json`.

## Coverage

Every line, branch and condition in a library's `include/` and `src/` must be run by a test. A `.cpp` file in `src/` that isn't built counts as missed.

```bash
sudo scripts/setup-ubuntu.sh --coverage   # once, on Ubuntu
scripts/coverage.sh                       # runs every test, lists what was missed, fails if anything was
```

A branch is one way a decision can go. `if (a && b)` is one line but four branches: `a` true and false, `b` true and false. A missed one is printed as `file:line:column: never true`.

A condition is one part of an `&&` or `||` decision. Tests must show that each one can change the result while the others stay the same (MC/DC). For `a && b` that takes three tests: both true, only `a` false, and only `b` false. A missed one is printed as `condition 2 never changes the result on its own`, counting from the left.

The full report is `build/linux-coverage/coverage/html/index.html`.

- **It's a floor, not the goal.** Code that ran isn't code that was checked: tests still have to assert what it does.
- **It's measured with Clang,** which lists only the decisions in the source. GCC adds branches of its own that no test can reach.
- **Leaving code out** needs a marker with the reason on the same line, and `lint` rejects one without. It's only for what a test can't make happen, or can't make happen reliably:
  - `// LCOV_EXCL_LINE: <why>`, or `LCOV_EXCL_START: <why>` to `LCOV_EXCL_STOP`
  - `// LCOV_EXCL_BR_LINE: <why>` leaves out only the line's branches and conditions
  - A marker on a line of its own is about the next line. The decision directly above left-out code is left out with it.
- **Clang can't count conditions** in a decision with another inside a call, like `a && f(b || c)`. The build only warns ("unsupported MC/DC boolean expression"), so give the inner part a name first.
- **Not seen:** templates that nothing uses, and code only Windows builds.

## clang-tidy and links

- **`scripts/tidy.sh`** runs `clang-tidy` on the libraries and tests, and any warning fails CI. Fix the code rather than turning a check off. If a warning really is wrong, use `// NOLINT(<check>): <why>` on that line.
  - It checks names too: types and enum values are `CamelCase`, variables, parameters, members and functions are `camelBack`, and class and global constants are `kCamelCase`. It accepts all capitals as `CamelCase`, so it misses names like `DIDNOTCONVERGE`.
- **`scripts/check_links.py`** checks the relative links in the docs, headings included. `lint` runs it.
