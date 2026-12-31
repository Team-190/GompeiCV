cmake_minimum_required(VERSION 3.28)

include(../../cmake/Version.cmake)
project(
  gompeicv_solver
  VERSION ${GOMPEICV_VERSION}
  DESCRIPTION "Pose solving for FRC cameras"
  LANGUAGES CXX
)
include(../../cmake/GompeiCV.cmake)

gompeicv_need(lens)
gompeicv_need(opencv)

# One target per part, so a project links only what it uses. The rest come with
# their stages (docs/ARCHITECTURE.md#targets).
add_library(gompeicv_solver_core src/core/frames.cpp src/core/result.cpp src/core/version.cpp)
add_library(gompeicv::solver_core ALIAS gompeicv_solver_core)
target_include_directories(gompeicv_solver_core PUBLIC include)
target_compile_definitions(gompeicv_solver_core PRIVATE GOMPEICV_VERSION="${PROJECT_VERSION}")
target_link_libraries(gompeicv_solver_core PUBLIC gompeicv::lens)
set_target_properties(gompeicv_solver_core PROPERTIES POSITION_INDEPENDENT_CODE ON)
gompeicv_target_defaults(gompeicv_solver_core)

# OpenCV is private: its types never appear in a public header.
add_library(gompeicv_solver_frame src/frame/closed_form.cpp src/frame/plane.cpp)
add_library(gompeicv::solver_frame ALIAS gompeicv_solver_frame)
target_include_directories(gompeicv_solver_frame PRIVATE src)
target_link_libraries(gompeicv_solver_frame PUBLIC gompeicv::solver_core PRIVATE opencv::calib3d)
set_target_properties(gompeicv_solver_frame PROPERTIES POSITION_INDEPENDENT_CODE ON)
gompeicv_target_defaults(gompeicv_solver_frame)

# Every part, for projects that don't need to choose.
add_library(gompeicv_solver INTERFACE)
add_library(gompeicv::solver ALIAS gompeicv_solver)
target_link_libraries(gompeicv_solver INTERFACE gompeicv::solver_core gompeicv::solver_frame)

gompeicv_declare_license(gompeicv::solver SPDX BSD-3-Clause FILES ../../LICENSE)
gompeicv_declare_license(gompeicv::solver_core SPDX BSD-3-Clause FILES ../../LICENSE)
gompeicv_declare_license(gompeicv::solver_frame SPDX BSD-3-Clause FILES ../../LICENSE)

if(GOMPEICV_TESTS)
  add_executable(
    gompeicv_solver_tests
    tests/closed_form_test.cpp
    tests/frames_test.cpp
    tests/inputs_test.cpp
    tests/lens_link_test.cpp
    tests/plane_test.cpp
    tests/result_test.cpp
    tests/scene.cpp
    tests/scene_test.cpp
    tests/solver_scenes.cpp
    tests/version_test.cpp
  )
  target_link_libraries(gompeicv_solver_tests PRIVATE gompeicv::solver GTest::gtest_main)
  # For the parts of the solvers that aren't in a public header.
  target_include_directories(gompeicv_solver_tests PRIVATE src)
  target_compile_definitions(gompeicv_solver_tests PRIVATE GOMPEICV_VERSION="${PROJECT_VERSION}")
  # Windows needs OpenCV's DLLs next to the program.
  if(COMMAND gompeicv_copy_opencv_libs)
    gompeicv_copy_opencv_libs(gompeicv_solver_tests)
  endif()
  gompeicv_target_defaults(gompeicv_solver_tests)
  gtest_discover_tests(gompeicv_solver_tests DISCOVERY_MODE PRE_TEST)
endif()
