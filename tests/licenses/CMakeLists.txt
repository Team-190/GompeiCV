# Checks cmake/Licenses.cmake on a program with made-up libraries. "engine" is
# an empty stand-in for a GPL tag engine such as NAPA.
# scripts/check_embedding.sh runs each CASE and looks at what comes out.
cmake_minimum_required(VERSION 3.28)
project(licenses VERSION 1.0.0 LANGUAGES CXX)
include(../../cmake/Licenses.cmake)

set(CASE "permissive" CACHE STRING "permissive, gpl, undeclared, unreviewed or late")

file(WRITE ${CMAKE_BINARY_DIR}/lib.cpp "")
file(WRITE ${CMAKE_BINARY_DIR}/main.cpp "int main() {}\n")
foreach(library detect engine extra)
  add_library(${library} STATIC ${CMAKE_BINARY_DIR}/lib.cpp)
endforeach()
add_library(detect::detect ALIAS detect)
gompeicv_declare_license(detect::detect SPDX BSD-3-Clause FILES ../../LICENSE)
gompeicv_declare_license(engine SPDX GPL-3.0-only FILES ../../licenses/GPL-3.0.txt)

add_executable(app ${CMAKE_BINARY_DIR}/main.cpp)
gompeicv_declare_license(app SPDX BSD-3-Clause FILES ../../LICENSE)
target_link_libraries(app PRIVATE detect::detect)
install(TARGETS app)

if(CASE STREQUAL "gpl")
  # Indirect and private, which is how an engine is linked.
  target_link_libraries(detect PRIVATE engine)
elseif(CASE STREQUAL "undeclared")
  target_link_libraries(app PRIVATE extra)
elseif(CASE STREQUAL "unreviewed")
  gompeicv_declare_license(extra SPDX GPL-2.0-only FILES ../../LICENSE)
  target_link_libraries(app PRIVATE extra)
endif()

gompeicv_package_licenses(app RESULT license)

if(CASE STREQUAL "late")
  target_link_libraries(app PRIVATE extra)
endif()

set(CPACK_PACKAGE_NAME app)
if(license MATCHES "^GPL")
  set(CPACK_PACKAGE_NAME app-gpl)
endif()
set(CPACK_PACKAGE_FILE_NAME ${CPACK_PACKAGE_NAME})
set(CPACK_RESOURCE_FILE_LICENSE "${license_FILE}")
set(CPACK_GENERATOR TGZ)
include(CPack)
