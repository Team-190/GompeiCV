# Dependencies, pinned (URL + SHA-256) in versions.json. A project that pulls a
# library in and already defines a target we need, such as Eigen3::Eigen, keeps
# its own, so there's only ever one copy of each.

include(FetchContent)

function(_gcv_declare name)
  string(JSON _url GET "${_gcv_versions}" cpp_deps ${name} url)
  string(JSON _sha GET "${_gcv_versions}" cpp_deps ${name} sha256)
  FetchContent_Declare(
    ${name}
    URL "${_url}"
    URL_HASH SHA256=${_sha}
    DOWNLOAD_EXTRACT_TIMESTAMP ON
    SYSTEM
  )
endfunction()

# gompeicv_need(<name>): makes one dependency's targets available. Each library
# asks only for what it uses. Names: eigen, opencv, googletest, and the
# libraries here: lens.
macro(gompeicv_need _gcv_name)
  if("${_gcv_name}" STREQUAL "eigen")
    if(NOT TARGET Eigen3::Eigen)
      _gcv_declare(eigen)
      # Pinned release: otherwise Eigen reports itself as "-dev" plus the
      # commit of the top-level project's repository.
      set(EIGEN_PRERELEASE_VERSION "")
      set(EIGEN_BUILD_VERSION "")
      FetchContent_MakeAvailable(eigen)
      gompeicv_declare_license(
        Eigen3::Eigen
        SPDX MPL-2.0
        # A few of its files are under the others, all permissive.
        FILES
          "${eigen_SOURCE_DIR}/COPYING.README"
          "${eigen_SOURCE_DIR}/COPYING.MPL2"
          "${eigen_SOURCE_DIR}/COPYING.BSD"
          "${eigen_SOURCE_DIR}/COPYING.MINPACK"
          "${eigen_SOURCE_DIR}/COPYING.APACHE"
      )
    endif()
  elseif("${_gcv_name}" STREQUAL "opencv")
    if(NOT TARGET opencv::calib3d)
      include(${_gcv_cmake_dir}/OpenCV.cmake)
    endif()
  elseif("${_gcv_name}" STREQUAL "googletest")
    if(NOT TARGET GTest::gtest_main)
      set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
      set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)
      # Match the dynamic MSVC runtime.
      set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
      _gcv_declare(googletest)
      FetchContent_MakeAvailable(googletest)
    endif()
  elseif("${_gcv_name}" STREQUAL "lens")
    if(NOT TARGET gompeicv::lens)
      add_subdirectory(${_gcv_cmake_dir}/../libs/lens "${CMAKE_CURRENT_BINARY_DIR}/_gompeicv/lens")
    endif()
  else()
    message(FATAL_ERROR "gompeicv_need: no dependency called ${_gcv_name}")
  endif()
endmacro()
