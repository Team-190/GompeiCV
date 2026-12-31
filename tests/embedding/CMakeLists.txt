# Another project that uses some of the libraries, the way the README says to.
# scripts/check_embedding.sh builds it once for each, so a library that only
# works next to the others fails.
cmake_minimum_required(VERSION 3.28)
project(embedding LANGUAGES CXX)

set(LIBRARIES "" CACHE STRING "Which to use: lens, detect, solve")
set(CMAKE_CXX_STANDARD 20)

include(FetchContent)
add_executable(embedding main.cpp)
foreach(library IN LISTS LIBRARIES)
  FetchContent_Declare(
    gompei${library}
    SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../.."
    SOURCE_SUBDIR libs/${library}
  )
  FetchContent_MakeAvailable(gompei${library})
  string(TOUPPER ${library} name)
  target_compile_definitions(embedding PRIVATE USE_${name})
endforeach()
if("lens" IN_LIST LIBRARIES)
  target_link_libraries(embedding PRIVATE gompeilens::gompeilens)
endif()
if("detect" IN_LIST LIBRARIES)
  target_link_libraries(embedding PRIVATE gompeidetect::core)
endif()
if("solve" IN_LIST LIBRARIES)
  target_link_libraries(embedding PRIVATE gompeisolve::frame)
endif()

# Nothing of ours but the library should come along.
if(TARGET GTest::gtest_main)
  message(FATAL_ERROR "The libraries' tests are being built in another project")
endif()
if(LIBRARIES STREQUAL "detect" AND (TARGET gompeilens::gompeilens OR TARGET opencv::core))
  message(FATAL_ERROR "GompeiDetect brings libraries it doesn't need")
endif()

gompeicv_declare_license(embedding SPDX BSD-3-Clause FILES ../../LICENSE)
gompeicv_package_licenses(embedding RESULT license)
if(NOT license STREQUAL "BSD-3-Clause")
  message(FATAL_ERROR "Expected a BSD program, got ${license}")
endif()
