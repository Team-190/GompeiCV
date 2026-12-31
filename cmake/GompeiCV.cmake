# The setup every library here shares. Each library includes it right after
# project(), so it can be built alone as well as with the others.

# Toolchain and dependency versions all come from versions.json.
include(${CMAKE_CURRENT_LIST_DIR}/Versions.cmake)

set(CMAKE_CXX_STANDARD ${GOMPEICV_CXX_STANDARD})
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
# No C++20 modules here; skip the dependency scan.
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)

# Off by default when another project pulls a library in.
option(GOMPEICV_TESTS "Build the tests" ${PROJECT_IS_TOP_LEVEL})
option(GOMPEICV_WERROR "Treat compiler warnings as errors" OFF)
option(GOMPEICV_SANITIZE "Build with AddressSanitizer and UBSan (GCC/Clang)" OFF)
option(GOMPEICV_COVERAGE "Count the lines, branches and conditions the tests run (Clang)" OFF)
if(GOMPEICV_COVERAGE AND NOT CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
  message(FATAL_ERROR "GOMPEICV_COVERAGE needs Clang: use the linux-coverage preset")
endif()

include(${CMAKE_CURRENT_LIST_DIR}/CompilerWarnings.cmake)
include(${CMAKE_CURRENT_LIST_DIR}/Licenses.cmake)
include(${CMAKE_CURRENT_LIST_DIR}/Dependencies.cmake)

if(GOMPEICV_TESTS)
  enable_testing()
  gompeicv_need(googletest)
  include(GoogleTest)
endif()
