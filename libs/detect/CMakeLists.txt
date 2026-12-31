cmake_minimum_required(VERSION 3.28)

include(../../cmake/Version.cmake)
project(
  GompeiDetect
  VERSION ${GOMPEICV_VERSION}
  DESCRIPTION "AprilTag and object detection behind one interface per kind"
  LANGUAGES CXX
)
include(../../cmake/GompeiCV.cmake)

# One target per part, and later one per engine, so a project links only what it
# uses (docs/decisions/D2-tags-and-objects-separate.md).
add_library(gompeidetect_core src/version.cpp)
add_library(gompeidetect::core ALIAS gompeidetect_core)
target_include_directories(gompeidetect_core PUBLIC include)
target_compile_definitions(gompeidetect_core PRIVATE GOMPEIDETECT_VERSION="${PROJECT_VERSION}")
set_target_properties(gompeidetect_core PROPERTIES POSITION_INDEPENDENT_CODE ON)
gompeicv_target_defaults(gompeidetect_core)

gompeicv_declare_license(gompeidetect::core SPDX BSD-3-Clause FILES ../../LICENSE)

if(GOMPEICV_TESTS)
  add_executable(gompeidetect_tests tests/version_test.cpp)
  target_link_libraries(gompeidetect_tests PRIVATE gompeidetect::core GTest::gtest_main)
  target_compile_definitions(gompeidetect_tests PRIVATE GOMPEIDETECT_VERSION="${PROJECT_VERSION}")
  gompeicv_target_defaults(gompeidetect_tests)
  gtest_discover_tests(gompeidetect_tests DISCOVERY_MODE PRE_TEST)
endif()
