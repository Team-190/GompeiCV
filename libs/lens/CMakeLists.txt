cmake_minimum_required(VERSION 3.28)

include(../../cmake/Version.cmake)
project(
  GompeiLens
  VERSION ${GOMPEICV_VERSION}
  DESCRIPTION "Camera capture, lens models and guided intrinsic calibration"
  LANGUAGES CXX
)
include(../../cmake/GompeiCV.cmake)

gompeicv_need(eigen)
gompeicv_need(opencv)

add_library(
  gompeilens
  src/lens/lens.cpp
  src/lens/lens_model.cpp
  src/opencv/opencv.cpp
  src/solver/degenerate.cpp
  src/solver/opencv_solver.cpp
  src/uncertainty/remainder.cpp
  src/uncertainty/uncertainty.cpp
  src/uncertainty/view_information.cpp
  src/version.cpp
)
add_library(gompeilens::gompeilens ALIAS gompeilens)
target_include_directories(gompeilens PUBLIC include PRIVATE src)
target_compile_definitions(gompeilens PRIVATE GOMPEILENS_VERSION="${PROJECT_VERSION}")
target_link_libraries(gompeilens PUBLIC Eigen3::Eigen opencv::core PRIVATE opencv::calib3d)
set_target_properties(gompeilens PROPERTIES POSITION_INDEPENDENT_CODE ON)
gompeicv_target_defaults(gompeilens)

gompeicv_declare_license(gompeilens::gompeilens SPDX BSD-3-Clause FILES ../../LICENSE)

if(GOMPEICV_TESTS)
  add_executable(
    gompeilens_tests
    tests/lens/jacobian_test.cpp
    tests/lens/lens_test.cpp
    tests/lens/projection_test.cpp
    tests/lens/unprojection_test.cpp
    tests/solver/solver_test.cpp
    tests/support/board_corners.cpp
    tests/support/board_corners_test.cpp
    tests/uncertainty/uncertainty_test.cpp
    tests/version_test.cpp
  )
  target_include_directories(gompeilens_tests PRIVATE tests)
  target_link_libraries(gompeilens_tests PRIVATE gompeilens::gompeilens GTest::gtest_main)
  target_compile_definitions(gompeilens_tests PRIVATE GOMPEILENS_VERSION="${PROJECT_VERSION}")
  if(COMMAND gompeicv_copy_opencv_libs)
    gompeicv_copy_opencv_libs(gompeilens_tests)
  endif()
  gompeicv_target_defaults(gompeilens_tests)
  gtest_discover_tests(gompeilens_tests DISCOVERY_MODE PRE_TEST)
endif()
