# Works out a program's licence from what it links, and packages the texts.
#
#   gompeicv_declare_license(<target or library name> SPDX <id> FILES <file>...)
#   gompeicv_package_licenses(<program> [ALSO <name>...] [RESULT <var>])
#
# gompeicv_package_licenses follows every library <program> links, including
# private and indirect ones. Configuring fails if one has no declared licence, or a licence
# that isn't listed in it. Call it after the program's last
# target_link_libraries and before include(CPack). RESULT gives the licence, and
# <var>_FILE its text. See docs/LICENSING.md.
#
# It can't see libraries that are loaded at run time or that a prebuilt library
# uses internally (FFmpeg inside OpenCV, for example). Name those with ALSO.

function(gompeicv_declare_license name)
  cmake_parse_arguments(PARSE_ARGV 1 A "" "SPDX" "FILES")
  if(NOT A_SPDX OR NOT A_FILES)
    message(FATAL_ERROR "gompeicv_declare_license(${name}): SPDX and FILES are required")
  endif()
  _gcv_license_real_name("${name}" name)
  set(files "")
  foreach(file IN LISTS A_FILES)
    get_filename_component(file "${file}" ABSOLUTE)
    if(NOT EXISTS "${file}")
      message(FATAL_ERROR "gompeicv_declare_license(${name}): ${file} doesn't exist")
    endif()
    list(APPEND files "${file}")
  endforeach()
  set_property(GLOBAL PROPERTY "_gcv_license_spdx_${name}" "${A_SPDX}")
  set_property(GLOBAL PROPERTY "_gcv_license_files_${name}" "${files}")
endfunction()

function(_gcv_license_real_name name out)
  if(TARGET "${name}")
    get_target_property(real "${name}" ALIASED_TARGET)
    if(real)
      set(name "${real}")
    endif()
  endif()
  set(${out} "${name}" PARENT_SCOPE)
endfunction()

# Everything <program> links, itself included, sorted.
function(_gcv_license_collect program also out)
  set(queue "${program}" ${also})
  set(seen "")
  while(queue)
    list(POP_FRONT queue item)
    # CMake's own markers for which folder a link came from.
    if(item MATCHES "^::@")
      continue()
    endif()
    while(item MATCHES "^\\$<(LINK_ONLY|BUILD_INTERFACE|BUILD_LOCAL_INTERFACE):(.*)>$")
      set(item "${CMAKE_MATCH_2}")
    endwhile()
    if(item STREQUAL "" OR item MATCHES "^\\$<INSTALL_INTERFACE:")
      continue()
    endif()
    _gcv_license_real_name("${item}" item)
    if(item IN_LIST seen)
      continue()
    endif()
    list(APPEND seen "${item}")
    if(TARGET "${item}")
      foreach(property LINK_LIBRARIES INTERFACE_LINK_LIBRARIES)
        get_target_property(links "${item}" ${property})
        if(links)
          list(APPEND queue ${links})
        endif()
      endforeach()
    endif()
  endwhile()
  list(SORT seen)
  set(${out} "${seen}" PARENT_SCOPE)
endfunction()

function(_gcv_license_check_unchanged program also expected)
  _gcv_license_collect("${program}" "${also}" now)
  if(NOT now STREQUAL expected)
    message(
      FATAL_ERROR
      "${program} links more libraries after gompeicv_package_licenses(${program}). Move that call later."
    )
  endif()
endfunction()

function(gompeicv_package_licenses program)
  cmake_parse_arguments(PARSE_ARGV 1 A "" "RESULT" "ALSO")
  # Licences that can go in either kind of build. Review a licence before adding
  # it. (Set in here so that projects using one library see them too.)
  set(
    permissive
    0BSD
    Apache-2.0
    BSD-2-Clause
    BSD-3-Clause
    BSL-1.0
    ISC
    MIT
    MPL-2.0
    Zlib
  )
  # Licences that make the whole program GPL-3.0.
  set(gpl3 GPL-3.0-only GPL-3.0-or-later)

  _gcv_license_collect("${program}" "${A_ALSO}" items)

  set(problems "")
  set(gpl "")
  set(texts "")
  foreach(item IN LISTS items)
    get_property(spdx GLOBAL PROPERTY "_gcv_license_spdx_${item}")
    get_property(files GLOBAL PROPERTY "_gcv_license_files_${item}")
    if(NOT spdx)
      string(APPEND problems "\n  ${item}: no gompeicv_declare_license()")
      continue()
    elseif(spdx IN_LIST gpl3)
      list(APPEND gpl "${item}")
    elseif(NOT spdx IN_LIST permissive)
      string(APPEND problems "\n  ${item}: ${spdx} hasn't been reviewed (see Licenses.cmake)")
    endif()
    # Libraries with the same licence text share one copy of it.
    set(text "")
    foreach(file IN LISTS files)
      set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${file}")
      file(READ "${file}" content)
      string(APPEND text "${content}\n")
    endforeach()
    string(SHA256 key "${text}")
    if(NOT key IN_LIST texts)
      list(APPEND texts "${key}")
      set(text_${key} "${text}")
      set(names_${key} "")
    endif()
    list(APPEND names_${key} "${item} (${spdx})")
  endforeach()
  if(problems)
    message(FATAL_ERROR "Can't work out the licence of ${program}:${problems}")
  endif()

  set(notices "Licences of ${program} and everything built into it.\n")
  string(REPEAT "=" 78 rule)
  foreach(key IN LISTS texts)
    list(JOIN names_${key} "\n" names)
    string(APPEND notices "\n${rule}\n${names}\n${rule}\n\n${text_${key}}")
  endforeach()

  if(gpl)
    set(result GPL-3.0-only)
    set(license "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../licenses/GPL-3.0.txt")
    list(JOIN gpl ", " because)
    message(
      WARNING
      "${program} has to be distributed under GPL-3.0, because it includes: ${because}"
    )
  else()
    get_property(result GLOBAL PROPERTY "_gcv_license_spdx_${program}")
    get_property(license GLOBAL PROPERTY "_gcv_license_files_${program}")
    list(GET license 0 license)
  endif()
  message(STATUS "Licence of ${program}: ${result}")

  set(dir "${CMAKE_CURRENT_BINARY_DIR}/licenses/${program}")
  configure_file("${license}" "${dir}/LICENSE.txt" COPYONLY)
  file(WRITE "${dir}/THIRD_PARTY_NOTICES.txt" "${notices}")
  add_custom_command(
    TARGET ${program}
    POST_BUILD
    COMMAND
      ${CMAKE_COMMAND} -E copy_directory "${dir}"
      "$<TARGET_FILE_DIR:${program}>/licenses/${program}"
    VERBATIM
  )
  install(
    FILES "${dir}/LICENSE.txt" "${dir}/THIRD_PARTY_NOTICES.txt"
    DESTINATION "share/doc/${program}"
  )

  cmake_language(
    EVAL CODE
      "cmake_language(DEFER DIRECTORY [[${CMAKE_SOURCE_DIR}]]
    CALL _gcv_license_check_unchanged [[${program}]] [[${A_ALSO}]] [[${items}]])"
  )
  if(A_RESULT)
    set(${A_RESULT} "${result}" PARENT_SCOPE)
    set(${A_RESULT}_FILE "${dir}/LICENSE.txt" PARENT_SCOPE)
  endif()
endfunction()
