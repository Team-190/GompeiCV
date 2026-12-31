# Reads versions.json (the single source of truth for versions). Fails early if
# the toolchain is older than the minimums pinned there.

set(_gcv_cmake_dir "${CMAKE_CURRENT_LIST_DIR}")
set(_gcv_versions_file "${CMAKE_CURRENT_LIST_DIR}/../versions.json")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${_gcv_versions_file}")
file(READ "${_gcv_versions_file}" _gcv_versions)

string(JSON _gcv_cmake_min GET "${_gcv_versions}" toolchain cmake_min)
string(JSON GOMPEICV_CXX_STANDARD GET "${_gcv_versions}" toolchain cxx_standard)
string(JSON _gcv_gcc_min GET "${_gcv_versions}" toolchain gcc_min)
string(JSON _gcv_msvc_min GET "${_gcv_versions}" toolchain msvc_min)

if(CMAKE_VERSION VERSION_LESS _gcv_cmake_min)
  message(FATAL_ERROR "CMake ${_gcv_cmake_min}+ required (versions.json), found ${CMAKE_VERSION}")
endif()
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU" AND CMAKE_CXX_COMPILER_VERSION VERSION_LESS _gcv_gcc_min)
  message(
    FATAL_ERROR
    "GCC ${_gcv_gcc_min}+ required (versions.json), found ${CMAKE_CXX_COMPILER_VERSION}"
  )
endif()
if(MSVC AND CMAKE_CXX_COMPILER_VERSION VERSION_LESS _gcv_msvc_min)
  message(
    FATAL_ERROR
    "MSVC ${_gcv_msvc_min}+ required (versions.json), found ${CMAKE_CXX_COMPILER_VERSION}"
  )
endif()
