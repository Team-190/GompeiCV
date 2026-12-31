cmake_minimum_required(VERSION 3.28)

include(../../cmake/Version.cmake)
project(
  GompeiSolve
  VERSION ${GOMPEICV_VERSION}
  DESCRIPTION "Pose solving for FRC cameras"
  LANGUAGES CXX
)
include(../../cmake/GompeiCV.cmake)

gompeicv_need(lens)
gompeicv_need(opencv)

# One target per part, so a project links only what it uses. The rest come with
# their stages (docs/ARCHITECTURE.md#targets).
add_library(gompeisolve_core src/core/frames.cpp src/core/result.cpp src/core/version.cpp)
add_library(gompeisolve::core ALIAS gompeisolve_core)
target_include_directories(gompeisolve_core PUBLIC include)
target_compile_definitions(gompeisolve_core PRIVATE GOMPEISOLVE_VERSION="${PROJECT_VERSION}")
target_link_libraries(gompeisolve_core PUBLIC gompeilens::gompeilens)
set_target_properties(gompeisolve_core PROPERTIES POSITION_INDEPENDENT_CODE ON)
gompeicv_target_defaults(gompeisolve_core)

# OpenCV is private: its types never appear in a public header.
add_library(gompeisolve_frame src/frame/closed_form.cpp src/frame/plane.cpp)
add_library(gompeisolve::frame ALIAS gompeisolve_frame)
target_include_directories(gompeisolve_frame PRIVATE src)
target_link_libraries(gompeisolve_frame PUBLIC gompeisolve::core PRIVATE opencv::calib3d)
set_target_properties(gompeisolve_frame PROPERTIES POSITION_INDEPENDENT_CODE ON)
gompeicv_target_defaults(gompeisolve_frame)

gompeicv_declare_license(gompeisolve::core SPDX BSD-3-Clause FILES ../../LICENSE)
gompeicv_declare_license(gompeisolve::frame SPDX BSD-3-Clause FILES ../../LICENSE)

if(GOMPEICV_TESTS)
  add_executable(
    gompeisolve_tests
    tests/closed_form_test.cpp
    tests/frames_test.cpp
    tests/gompeilens_test.cpp
    tests/inputs_test.cpp
    tests/plane_test.cpp
    tests/result_test.cpp
    tests/scene.cpp
    tests/scene_test.cpp
    tests/solver_scenes.cpp
    tests/version_test.cpp
  )
  target_link_libraries(gompeisolve_tests PRIVATE gompeisolve::frame GTest::gtest_main)
  # For the parts of the solvers that aren't in a public header.
  target_include_directories(gompeisolve_tests PRIVATE src)
  target_compile_definitions(gompeisolve_tests PRIVATE GOMPEISOLVE_VERSION="${PROJECT_VERSION}")
  # Windows needs OpenCV's DLLs next to the program.
  if(COMMAND gompeicv_copy_opencv_libs)
    gompeicv_copy_opencv_libs(gompeisolve_tests)
  endif()
  gompeicv_target_defaults(gompeisolve_tests)
  gtest_discover_tests(gompeisolve_tests DISCOVERY_MODE PRE_TEST)
endif()
