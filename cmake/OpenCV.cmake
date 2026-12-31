# Prebuilt OpenCV shared libraries from WPILib's Maven, pinned by version and
# SHA-256 in versions.json (opencv). Creates an imported target for each
# module below, e.g. opencv::calib3d. To use another module, add it to the
# list and give its dependencies.
#
# Windows Debug builds use the "debug" artifacts so the MSVC runtime matches.
# gompeicv_copy_opencv_libs(<target>) copies the DLLs next to an executable
# on Windows; on Linux the build RPATH finds the .so files.

if(WIN32)
  set(_gcv_cv_os windows)
  set(_gcv_cv_arch x86-64)
  if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    set(_gcv_cv_classifier windowsx86-64debug)
    set(_gcv_cv_suffix d)
  else()
    set(_gcv_cv_classifier windowsx86-64)
    set(_gcv_cv_suffix "")
  endif()
elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND CMAKE_SYSTEM_PROCESSOR MATCHES "x86_64|AMD64")
  set(_gcv_cv_os linux)
  set(_gcv_cv_arch x86-64)
  set(_gcv_cv_classifier linuxx86-64)
  set(_gcv_cv_suffix "")
elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND CMAKE_SYSTEM_PROCESSOR MATCHES "aarch64|arm64")
  set(_gcv_cv_os linux)
  set(_gcv_cv_arch arm64)
  set(_gcv_cv_classifier linuxarm64)
  set(_gcv_cv_suffix "")
else()
  message(
    FATAL_ERROR
    "Prebuilt OpenCV: unsupported platform ${CMAKE_SYSTEM_NAME}/${CMAKE_SYSTEM_PROCESSOR}"
  )
endif()

string(JSON _gcv_cv_version GET "${_gcv_versions}" opencv version)
string(JSON _gcv_cv_url GET "${_gcv_versions}" opencv base_url)

foreach(_kind headers ${_gcv_cv_classifier})
  string(JSON _sha GET "${_gcv_versions}" opencv sha256 "${_kind}")
  FetchContent_Declare(
    opencv_${_kind}
    URL "${_gcv_cv_url}/${_gcv_cv_version}/opencv-cpp-${_gcv_cv_version}-${_kind}.zip"
    URL_HASH SHA256=${_sha}
    DOWNLOAD_EXTRACT_TIMESTAMP ON
  )
  FetchContent_MakeAvailable(opencv_${_kind})
endforeach()
set(_headers "${opencv_headers_SOURCE_DIR}")
set(_libdir "${opencv_${_gcv_cv_classifier}_SOURCE_DIR}/${_gcv_cv_os}/${_gcv_cv_arch}/shared")

# 4.10.0-3 -> opencv_core4100.dll and libopencv_core.so.4.10
if(NOT _gcv_cv_version MATCHES "^([0-9]+)\\.([0-9]+)\\.([0-9]+)")
  message(FATAL_ERROR "versions.json opencv.version: can't read ${_gcv_cv_version}")
endif()
set(_gcv_cv_digits "${CMAKE_MATCH_1}${CMAKE_MATCH_2}${CMAKE_MATCH_3}")
set(_gcv_cv_soversion "${CMAKE_MATCH_1}.${CMAKE_MATCH_2}")

# Each module's direct dependencies.
set(_gcv_cv_deps_core "")
set(_gcv_cv_deps_imgproc core)
set(_gcv_cv_deps_imgcodecs imgproc)
set(_gcv_cv_deps_flann core)
set(_gcv_cv_deps_features2d flann imgproc)
set(_gcv_cv_deps_calib3d features2d)
set(_gcv_cv_deps_dnn imgproc)
set(_gcv_cv_deps_objdetect calib3d dnn)

set(GOMPEICV_OPENCV_RUNTIME_FILES "")
foreach(
  _module
  core
  imgproc
  imgcodecs
  flann
  features2d
  calib3d
  dnn
  objdetect
)
  add_library(opencv::${_module} SHARED IMPORTED GLOBAL)
  if(WIN32)
    set(_base "${_libdir}/opencv_${_module}${_gcv_cv_digits}${_gcv_cv_suffix}")
    set(_runtime "${_base}.dll")
    set_target_properties(opencv::${_module} PROPERTIES IMPORTED_IMPLIB "${_base}.lib")
  else()
    set(_runtime "${_libdir}/libopencv_${_module}.so.${_gcv_cv_soversion}")
  endif()
  if(NOT EXISTS "${_runtime}")
    message(
      FATAL_ERROR
      "OpenCV ${_module}: expected ${_runtime} in the ${_gcv_cv_classifier} artifact"
    )
  endif()
  list(TRANSFORM _gcv_cv_deps_${_module} PREPEND "opencv::" OUTPUT_VARIABLE _deps)
  set_target_properties(
    opencv::${_module}
    PROPERTIES
      IMPORTED_LOCATION "${_runtime}"
      INTERFACE_INCLUDE_DIRECTORIES "${_headers}"
      INTERFACE_SYSTEM_INCLUDE_DIRECTORIES "${_headers}"
      INTERFACE_LINK_LIBRARIES "${_deps}"
  )
  gompeicv_declare_license(
    opencv::${_module}
    SPDX Apache-2.0
    FILES "${opencv_headers_SOURCE_DIR}/LICENSE"
  )
  list(APPEND GOMPEICV_OPENCV_RUNTIME_FILES "${_runtime}")
endforeach()
set(
  GOMPEICV_OPENCV_RUNTIME_FILES
  "${GOMPEICV_OPENCV_RUNTIME_FILES}"
  CACHE INTERNAL
  "OpenCV shared libraries"
)

function(gompeicv_copy_opencv_libs target)
  if(WIN32)
    add_custom_command(
      TARGET ${target}
      POST_BUILD
      COMMAND
        ${CMAKE_COMMAND} -E copy_if_different ${GOMPEICV_OPENCV_RUNTIME_FILES}
        "$<TARGET_FILE_DIR:${target}>"
      COMMAND_EXPAND_LISTS
      VERBATIM
    )
  endif()
endfunction()
