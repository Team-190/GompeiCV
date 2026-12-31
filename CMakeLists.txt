cmake_minimum_required(VERSION 3.28)

project(
  GompeiLens
  VERSION 0.1.0
  DESCRIPTION "Camera capture, lens models and guided intrinsic calibration"
  LANGUAGES CXX
)

# Toolchain and dependency versions all come from versions.json.
include(cmake/Versions.cmake)

set(CMAKE_CXX_STANDARD ${GOMPEILENS_CXX_STANDARD})
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
# No C++20 modules here; skip the dependency scan.
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)

# Off by default when another project pulls GompeiLens in.
option(GOMPEILENS_TESTS "Build the tests" ${PROJECT_IS_TOP_LEVEL})
option(GOMPEILENS_WERROR "Treat compiler warnings as errors" OFF)
option(GOMPEILENS_SANITIZE "Build with AddressSanitizer and UBSan (GCC/Clang)" OFF)
option(GOMPEILENS_COVERAGE "Count the lines, branches and conditions the tests run (Clang)" OFF)
if(GOMPEILENS_COVERAGE AND NOT CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
  message(FATAL_ERROR "GOMPEILENS_COVERAGE needs Clang: use the linux-coverage preset")
endif()

include(cmake/CompilerWarnings.cmake)
include(cmake/Dependencies.cmake)
if(GOMPEILENS_TESTS)
  enable_testing()
endif()

add_library(
  gompeilens
  src/degenerate.cpp
  src/lens.cpp
  src/lens_model.cpp
  src/opencv.cpp
  src/opencv_solver.cpp
  src/remainder.cpp
  src/uncertainty.cpp
  src/version.cpp
  src/view_information.cpp
)
add_library(gompeilens::gompeilens ALIAS gompeilens)
target_include_directories(gompeilens PUBLIC include)
target_compile_definitions(gompeilens PRIVATE GOMPEILENS_VERSION="${PROJECT_VERSION}")
target_link_libraries(gompeilens PUBLIC Eigen3::Eigen opencv::core PRIVATE opencv::calib3d)
set_target_properties(gompeilens PROPERTIES POSITION_INDEPENDENT_CODE ON)
gompeilens_target_defaults(gompeilens)

if(GOMPEILENS_TESTS)
  add_executable(
    gompeilens_tests
    tests/board_corners.cpp
    tests/board_corners_test.cpp
    tests/jacobian_test.cpp
    tests/lens_test.cpp
    tests/projection_test.cpp
    tests/solver_test.cpp
    tests/uncertainty_test.cpp
    tests/unprojection_test.cpp
    tests/version_test.cpp
  )
  target_link_libraries(gompeilens_tests PRIVATE gompeilens::gompeilens GTest::gtest_main)
  target_compile_definitions(gompeilens_tests PRIVATE GOMPEILENS_VERSION="${PROJECT_VERSION}")
  if(COMMAND gompeilens_copy_opencv_libs)
    gompeilens_copy_opencv_libs(gompeilens_tests)
  endif()
  gompeilens_target_defaults(gompeilens_tests)
  gtest_discover_tests(gompeilens_tests DISCOVERY_MODE PRE_TEST)
endif()
