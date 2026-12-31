# Builds every library together, for development and CI. Other projects add one
# library's folder instead (README.md#use-one-from-another-cmake-project).
cmake_minimum_required(VERSION 3.28)

include(cmake/Version.cmake)
project(
  GompeiCV
  VERSION ${GOMPEICV_VERSION}
  DESCRIPTION "Lens models, detection and pose solving for FRC cameras"
  LANGUAGES CXX
)
include(cmake/GompeiCV.cmake)

add_subdirectory(libs/lens)
add_subdirectory(libs/detector)
add_subdirectory(libs/solver)
