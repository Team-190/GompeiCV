# Eigen, OpenCV and GoogleTest, pinned (URL + SHA-256) in versions.json. A
# project that pulls GompeiLens in and already has Eigen3::Eigen or the
# opencv:: targets keeps its own, so there's only ever one copy of each.

include(FetchContent)

function(_gl_declare name)
  string(JSON _url GET "${_gl_versions}" cpp_deps ${name} url)
  string(JSON _sha GET "${_gl_versions}" cpp_deps ${name} sha256)
  FetchContent_Declare(
    ${name}
    URL "${_url}"
    URL_HASH SHA256=${_sha}
    DOWNLOAD_EXTRACT_TIMESTAMP ON
    SYSTEM
  )
endfunction()

if(NOT TARGET Eigen3::Eigen)
  _gl_declare(eigen)
  FetchContent_MakeAvailable(eigen)
endif()

if(NOT TARGET opencv::calib3d)
  include(${CMAKE_CURRENT_LIST_DIR}/OpenCV.cmake)
endif()

if(GOMPEILENS_TESTS)
  if(NOT TARGET GTest::gtest_main)
    set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
    set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)
    # Match the dynamic MSVC runtime.
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    _gl_declare(googletest)
    FetchContent_MakeAvailable(googletest)
  endif()
  include(GoogleTest)
endif()
