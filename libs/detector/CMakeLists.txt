cmake_minimum_required(VERSION 3.28)

include(../../cmake/Version.cmake)
project(
  gompeicv_detector
  VERSION ${GOMPEICV_VERSION}
  DESCRIPTION "AprilTag and object detection behind one interface per kind"
  LANGUAGES CXX
)
include(../../cmake/GompeiCV.cmake)

# What every engine shares. Each engine gets a target of its own later, and is
# never linked from here, so nobody gets one they didn't ask for: NAPA is GPL
# (docs/decisions/D3-engines-are-targets.md).
add_library(gompeicv_detector src/version.cpp)
add_library(gompeicv::detector ALIAS gompeicv_detector)
target_include_directories(gompeicv_detector PUBLIC include)
target_compile_definitions(gompeicv_detector PRIVATE GOMPEICV_VERSION="${PROJECT_VERSION}")
set_target_properties(gompeicv_detector PROPERTIES POSITION_INDEPENDENT_CODE ON)
gompeicv_target_defaults(gompeicv_detector)

gompeicv_declare_license(gompeicv::detector SPDX BSD-3-Clause FILES ../../LICENSE)

if(GOMPEICV_TESTS)
  add_executable(gompeicv_detector_tests tests/version_test.cpp)
  target_link_libraries(gompeicv_detector_tests PRIVATE gompeicv::detector GTest::gtest_main)
  target_compile_definitions(gompeicv_detector_tests PRIVATE GOMPEICV_VERSION="${PROJECT_VERSION}")
  gompeicv_target_defaults(gompeicv_detector_tests)
  gtest_discover_tests(gompeicv_detector_tests DISCOVERY_MODE PRE_TEST)
endif()
