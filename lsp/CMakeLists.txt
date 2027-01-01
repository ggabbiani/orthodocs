#
# OrthoDocs language server
#
# This file is part of the 'OrthoDocs' (ODOX) project.
#
# Copyright © 2026, Giampiero Gabbiani (giampiero@gabbiani.org)
#
# SPDX-License-Identifier: GPL-3.0-or-later
#

# the OpenSCAD built-ins, compiled in: configure runs again when they change
set(ODOX_BUILTINS_SCAD "${CMAKE_CURRENT_SOURCE_DIR}/builtins/builtins.scad")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${ODOX_BUILTINS_SCAD}")
file(READ "${ODOX_BUILTINS_SCAD}" ODOX_BUILTINS)
configure_file(src/builtins.cpp.in builtins.cpp @ONLY)

# protocol library: kept apart from main() for testing
add_library(lsp STATIC
  src/convert.cpp
  src/server.cpp
  src/transport.cpp
  "${CMAKE_CURRENT_BINARY_DIR}/builtins.cpp"
)
target_include_directories(lsp
  PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)
target_link_libraries(lsp
  PUBLIC
    nlohmann_json::nlohmann_json
    ${ORTHODOCS_LIBS}
)

set(ODOX_LSP orthodocs-lsp)
add_executable(${ODOX_LSP}
  src/main.cpp
)
target_link_libraries(${ODOX_LSP}
  PRIVATE
    CLI11::CLI11
    lsp
)
target_link_options(${ODOX_LSP} PRIVATE ${ODOX_STATIC_RUNTIME})
# src/main.cpp includes the generated commons/version_commit.h
add_dependencies(${ODOX_LSP} odox_version_commit)
# no wrapper needed: the data directory (SPDX database) is not used by parsing
install(
  TARGETS
    ${ODOX_LSP}
  RUNTIME
    DESTINATION "${CMAKE_INSTALL_BINDIR}"
    COMPONENT runtime
)

###############################################################################
# unit tests
###############################################################################
if (ODOX_UNIT_TESTS)
  add_executable(ut-lsp tests/ut-lsp.cpp)
  target_link_libraries(ut-lsp
    PRIVATE
      Boost::unit_test_framework
      lsp
      $<$<PLATFORM_ID:Windows>:ICU::in ICU::dt ICU::uc>
  )
  add_test(NAME lsp-unit COMMAND ut-lsp)
  set_tests_properties(lsp-unit PROPERTIES LABELS "LSP;UNIT_TEST")
endif()

###############################################################################
# end-to-end tests: a message sequence sent to the server, the replies
# compared with the expected ones (see bin/lsp_test.py)
###############################################################################
if (ODOX_UNIT_TESTS AND Python_FOUND)
  function(lsp_test)
    set(options NO_DECORATIONS)
    set(oneValueArgs NAME EXIT)
    set(multiValueArgs OPTIONS)
    cmake_parse_arguments(LSP "${options}" "${oneValueArgs}" "${multiValueArgs}" ${ARGN})
    if (NOT DEFINED LSP_EXIT)
      set(LSP_EXIT 0)
    endif()
    set(LSP_COMMAND "${Python_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/bin/lsp_test.py"
      --exit ${LSP_EXIT}
      "$<TARGET_FILE:${ODOX_LSP}>"
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/${LSP_NAME}.in.json"
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/${LSP_NAME}.out.json"
      ${LSP_OPTIONS}
    )
    # NO_DECORATIONS appends '--decorations ""': an empty argument is lost
    # when expanding a list, so it is written here, in the command itself
    if (LSP_NO_DECORATIONS)
      add_test(NAME lsp-${LSP_NAME} COMMAND ${LSP_COMMAND} --decorations "")
    else()
      add_test(NAME lsp-${LSP_NAME} COMMAND ${LSP_COMMAND})
    endif()
    # library directories from the options only: not from the environment
    set_tests_properties(lsp-${LSP_NAME} PROPERTIES
      LABELS "LSP;Python"
      ENVIRONMENT "OPENSCADPATH=;XDG_DATA_HOME=${CMAKE_CURRENT_BINARY_DIR}/no-libraries;HOME=${CMAKE_CURRENT_BINARY_DIR}/no-home;USERPROFILE=${CMAKE_CURRENT_BINARY_DIR}/no-home"
    )
  endfunction()

  lsp_test(NAME lifecycle)
  lsp_test(NAME definition)
  lsp_test(NAME diagnostics)
  lsp_test(NAME hover)
  # no decoration: '//!', '///' and '/**' read without their decoration
  lsp_test(NAME hover-nodecorations NO_DECORATIONS)
  lsp_test(NAME outline)
  lsp_test(NAME protocol-errors EXIT 1)
  lsp_test(NAME semantic)
  lsp_test(NAME semantic-tokens)
  # statement blocks, child blocks, for and let variables
  lsp_test(NAME statements)
  # '$' variables: dynamic scope, passed to modules that don't declare them
  lsp_test(NAME special-variables)
  lsp_test(NAME libraries OPTIONS --lib-path "${CMAKE_CURRENT_SOURCE_DIR}/test-libraries")
  # go to definition on the file of 'include' and 'use', with and without
  # LocationLink in the client
  lsp_test(NAME include-definition OPTIONS --lib-path "${CMAKE_CURRENT_SOURCE_DIR}/test-libraries")
  lsp_test(NAME include-definition-links OPTIONS --lib-path "${CMAKE_CURRENT_SOURCE_DIR}/test-libraries")
  # few built-ins, to keep the expected lists short
  lsp_test(NAME completion OPTIONS --builtins "${CMAKE_CURRENT_SOURCE_DIR}/tests/builtins/builtins.scad")
  lsp_test(NAME completion-paths OPTIONS --lib-path "${CMAKE_CURRENT_SOURCE_DIR}/test-libraries")
  lsp_test(NAME images OPTIONS --src-root "${CMAKE_CURRENT_SOURCE_DIR}/tests/images/src" --doc-root "${CMAKE_CURRENT_SOURCE_DIR}/tests/images/docs")
  # the OpenSCAD built-ins: a fake file with a deprecated and an experimental module
  lsp_test(NAME builtins OPTIONS --builtins "${CMAKE_CURRENT_SOURCE_DIR}/tests/builtins/builtins.scad")

  # bin/builtins.py on fake OpenSCAD sources: its result must be the file used
  # by the 'builtins' test above
  add_test(
    NAME builtins-generate
    COMMAND "${Python_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/bin/builtins.py"
      --openscad "${CMAKE_CURRENT_SOURCE_DIR}/tests/builtins/openscad" --minimum 1
      --out "${CMAKE_CURRENT_BINARY_DIR}/builtins-generated.scad"
  )
  add_test(
    NAME builtins-compare
    COMMAND "${CMAKE_COMMAND}" -E compare_files --ignore-eol
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/builtins/builtins.scad"
      "${CMAKE_CURRENT_BINARY_DIR}/builtins-generated.scad"
  )
  set_tests_properties(builtins-generate PROPERTIES LABELS "LSP;Python" FIXTURES_SETUP builtins-generated)
  set_tests_properties(builtins-compare  PROPERTIES LABELS "LSP;Python" FIXTURES_REQUIRED builtins-generated)
endif()
