# gompeilens_target_defaults(<target>): warnings (optionally as errors),
# sanitizers and coverage counters for GompeiLens's own targets. Third-party targets are left alone.
function(gompeilens_target_defaults target)
  if(MSVC)
    target_compile_options(${target} PRIVATE /W4 /permissive- /utf-8 /Zc:__cplusplus)
    target_compile_definitions(${target} PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
    if(GOMPEILENS_WERROR)
      target_compile_options(${target} PRIVATE /WX)
    endif()
  else()
    target_compile_options(
      ${target}
      PRIVATE
        -Wall
        -Wextra
        -Wpedantic
        -Wshadow
        -Wconversion
        -Wsign-conversion
        -Wnon-virtual-dtor
        -Wold-style-cast
        -Woverloaded-virtual
    )
    if(GOMPEILENS_WERROR)
      target_compile_options(${target} PRIVATE -Werror)
    endif()
    if(GOMPEILENS_SANITIZE)
      target_compile_options(
        ${target}
        PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all
      )
      target_link_options(${target} PRIVATE -fsanitize=address,undefined)
    endif()
    if(GOMPEILENS_COVERAGE)
      # %p: a file per process, since ctest runs each test in its own. Atomic
      # counters, because the session and capture use threads.
      target_compile_options(
        ${target}
        PRIVATE
          "-fprofile-instr-generate=${CMAKE_BINARY_DIR}/profiles/%p.profraw"
          -fcoverage-mapping
          -fcoverage-mcdc
          -fprofile-update=atomic
      )
      target_link_options(${target} PRIVATE -fprofile-instr-generate)
    endif()
  endif()
endfunction()
