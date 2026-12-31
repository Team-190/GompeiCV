# Licensing

Everything here is [BSD 3-Clause](../LICENSE), except the figures in the [camera guide](../libs/lens/docs/camera-guide/camera-guide.pdf). Those are other people's, under the licences in its last section. A program that uses it also has to include the notices of what it links. `cmake/Licenses.cmake` collects them, so nobody has to keep a list by hand.

## In your project

After the program's last `target_link_libraries`, and before `include(CPack)`:

```cmake
gompeicv_declare_license(my_app SPDX BSD-3-Clause FILES LICENSE)
gompeicv_package_licenses(my_app RESULT license)

set(CPACK_PACKAGE_NAME my_app)
if(license MATCHES "^GPL")
  set(CPACK_PACKAGE_NAME my_app-gpl)
endif()
set(CPACK_RESOURCE_FILE_LICENSE "${license_FILE}")
include(CPack)
```

The functions are there once any library from this repo has been added.

`gompeicv_package_licenses` follows everything the program links, works out the program's licence, and puts `LICENSE.txt` and `THIRD_PARTY_NOTICES.txt` next to the program and in its package. Configuring fails if:

- something it links has no declared licence
- a licence isn't on the reviewed list in `cmake/Licenses.cmake`
- the program links something else after the call

Our libraries, and the Eigen and OpenCV they download, are already declared. **Declare the rest yourself,** including your own Eigen or OpenCV if you bring them:

```cmake
gompeicv_declare_license(apriltag::apriltag SPDX BSD-2-Clause FILES third_party/apriltag/LICENSE.md)
```

### What it can't see

- **Libraries that aren't linked:** ones loaded at run time, or copied into a package some other way. Declare them, and name them with `ALSO`.
- **Libraries inside a prebuilt one.** WPILib's OpenCV has others built in, such as zlib, libpng, libjpeg-turbo and OpenJPEG, and its download only includes OpenCV's own licence. **Before a release that ships it,** declare the ones in the modules you ship, and add them with `ALSO`.
- **Code copied or ported into a project.** Add its notice to that project's own `FILES`.

## GPL engines

The detector's NAPA engine will be GPL-3.0-only, and off by default ([D5](../libs/detector/docs/decisions/D5-napa-is-optional.md)). Turning it on doesn't change the licence of anything here. It means the finished program has to be distributed under GPL-3.0, and `gompeicv_package_licenses` switches to that by itself, with a warning.

A GPL release also needs the **complete source for that exact build**: the program, these libraries, NAPA and the build scripts. GitHub's automatic source archive leaves out what CMake downloads. Nothing here collects it yet.

## Adding a dependency

1. Pin it in `versions.json`, and add it to `gompeicv_need` in `cmake/Dependencies.cmake`.
2. Call `gompeicv_declare_license` there, with the licence file from its own source.
3. If its licence isn't on the list in `cmake/Licenses.cmake`, check it works with BSD and GPL-3.0 programs before adding it.

A GPL dependency has to be optional, off by default, and in a target of its own. Download it when building. **Never copy GPL code into this repo.**
