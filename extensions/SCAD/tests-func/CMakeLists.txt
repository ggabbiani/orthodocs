# functional tests for the current language extension ${LANGUAGE_LIB}

# parse tests
function(parse_test)
  set(options )
  set(oneValueArgs NAME RULE FILE)
  set(multiValueArgs PASS_REGULAR_EXPRESSION FAIL_REGULAR_EXPRESSION)
  cmake_parse_arguments(TEST "${options}" "${oneValueArgs}" "${multiValueArgs}" ${ARGN})
  set(TEST_NAME parse-${TEST_NAME})
  set(test_default "^line")
  # the CLASS_PATH has a different separator in Windows so we set it accordingly
  get_target_property(JAR_DIRECTORY ${LANGUAGE_JAR} BINARY_DIR)
  if (WIN32)
    set(CLASS_PATH "${JAR_DIRECTORY}/${LANGUAGE_JAR}.jar;${ANTLR_EXECUTABLE}")
  else()
    set(CLASS_PATH "${JAR_DIRECTORY}/${LANGUAGE_JAR}.jar:${ANTLR_EXECUTABLE}")
  endif()
  add_test(
    NAME ${TEST_NAME}
    COMMAND "${Java_JAVA_EXECUTABLE}" -cp "${CLASS_PATH}" -Xmx500M org.antlr.v4.gui.TestRig "${LANGUAGE}" "${TEST_RULE}" "${TEST_FILE}"
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/parse-tests"
  )
  if (DEFINED TEST_PASS_REGULAR_EXPRESSION)
    if (TEST_PASS_REGULAR_EXPRESSION STREQUAL "DEFAULT")
      set(value ${test_default})
    else()
      set(value ${TEST_PASS_REGULAR_EXPRESSION})
    endif()
    set_property(TEST "${TEST_NAME}" PROPERTY PASS_REGULAR_EXPRESSION "${value}")
    # message("${TEST_NAME} TEST_PASS_REGULAR_EXPRESSION: ${TEST_PASS_REGULAR_EXPRESSION} (${value})")
  endif()
  if (DEFINED TEST_FAIL_REGULAR_EXPRESSION)
    if (TEST_FAIL_REGULAR_EXPRESSION STREQUAL "DEFAULT")
      set(value ${test_default})
    else()
      set(value ${TEST_FAIL_REGULAR_EXPRESSION})
    endif()
    set_property(TEST "${TEST_NAME}" PROPERTY FAIL_REGULAR_EXPRESSION "${value}")
    # message("${TEST_NAME} TEST_FAIL_REGULAR_EXPRESSION: ${TEST_FAIL_REGULAR_EXPRESSION} (${value})")
  endif()
  set_tests_properties(${TEST_NAME}
    PROPERTIES
      RUN_SERIAL TRUE
      LABELS PARSE
  )
endfunction(parse_test)

# annotation style recognition tests
function(style_recon_test)
  set(options)
  set(oneValueArgs STYLE)
  set(multiValueArgs FILES)
  cmake_parse_arguments(TEST "${options}" "${oneValueArgs}" "${multiValueArgs}" ${ARGN})
  set(TEST_NAME style-recon-${TEST_STYLE})
  add_test(
    NAME ${TEST_NAME}
    COMMAND style-factory-test -s annotation-styles -e ${TEST_STYLE} ${TEST_FILES}
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
  )
  set_tests_properties(${TEST_NAME}
    PROPERTIES
      RUN_SERIAL TRUE
      LABELS STYLE
  )
endfunction(style_recon_test)

add_executable(style-factory-test
  style-factory-test.cpp
)
target_include_directories(style-factory-test PRIVATE ../src)
target_link_libraries(style-factory-test commons ${LANGUAGE_LIB} CLI11::CLI11 spdlog::spdlog)
# cmake_print_variables(LANGUAGE_LIB)
# cmake_print_properties(TARGETS style-factory-test PROPERTIES INCLUDE_DIRECTORIES)

parse_test(NAME all           RULE pkg  FILE all.scad           FAIL_REGULAR_EXPRESSION DEFAULT)
parse_test(NAME assert        RULE pkg  FILE assert.scad        FAIL_REGULAR_EXPRESSION DEFAULT)
parse_test(NAME assignments   RULE pkg  FILE assignment.scad    FAIL_REGULAR_EXPRESSION DEFAULT)
parse_test(NAME bitwise       RULE pkg  FILE bitwise.scad       FAIL_REGULAR_EXPRESSION DEFAULT)
# the generated OpenSCAD built-ins loaded by the language server
parse_test(NAME builtins      RULE pkg  FILE "${PROJECT_SOURCE_DIR}/lsp/builtins/builtins.scad" FAIL_REGULAR_EXPRESSION DEFAULT)
parse_test(NAME comments      RULE pkg  FILE comments.scad      FAIL_REGULAR_EXPRESSION DEFAULT)
parse_test(NAME error         RULE pkg  FILE error.scad         PASS_REGULAR_EXPRESSION DEFAULT)
parse_test(NAME error_no_child          RULE pkg  FILE error_no_child.scad          PASS_REGULAR_EXPRESSION DEFAULT)
parse_test(NAME error_lc_outside_vector RULE pkg  FILE error_lc_outside_vector.scad PASS_REGULAR_EXPRESSION DEFAULT)
parse_test(NAME error_lc_range          RULE pkg  FILE error_lc_range.scad          PASS_REGULAR_EXPRESSION DEFAULT)
parse_test(NAME error_use_nested        RULE pkg  FILE error_use_nested.scad        PASS_REGULAR_EXPRESSION DEFAULT)
parse_test(NAME error_use_child         RULE pkg  FILE error_use_child.scad         PASS_REGULAR_EXPRESSION DEFAULT)
parse_test(NAME error_child_assignment  RULE pkg  FILE error_child_assignment.scad  PASS_REGULAR_EXPRESSION DEFAULT)
parse_test(NAME error_child_function    RULE pkg  FILE error_child_function.scad    PASS_REGULAR_EXPRESSION DEFAULT)
parse_test(NAME error_child_module      RULE pkg  FILE error_child_module.scad      PASS_REGULAR_EXPRESSION DEFAULT)
parse_test(NAME functions     RULE pkg  FILE functions.scad     FAIL_REGULAR_EXPRESSION DEFAULT)
parse_test(NAME func_lit      RULE pkg  FILE func_lit.scad      FAIL_REGULAR_EXPRESSION DEFAULT)
parse_test(NAME func_lit_bug  RULE pkg  FILE bug.scad           FAIL_REGULAR_EXPRESSION DEFAULT)
parse_test(NAME hex           RULE pkg  FILE hex.scad           FAIL_REGULAR_EXPRESSION DEFAULT)
parse_test(NAME if_statement  RULE pkg  FILE if_statement.scad  FAIL_REGULAR_EXPRESSION DEFAULT)
parse_test(NAME includes      RULE pkg  FILE includes.scad      FAIL_REGULAR_EXPRESSION DEFAULT)
parse_test(NAME intersection_for RULE pkg FILE intersection_for.scad FAIL_REGULAR_EXPRESSION DEFAULT)
parse_test(NAME lc_advanced   RULE pkg  FILE lc_advanced.scad   FAIL_REGULAR_EXPRESSION DEFAULT)
parse_test(NAME lc_each       RULE pkg  FILE lc_each.scad       FAIL_REGULAR_EXPRESSION DEFAULT)
parse_test(NAME lc_generators RULE pkg  FILE lc_generators.scad FAIL_REGULAR_EXPRESSION DEFAULT)
parse_test(NAME lc_for        RULE pkg  FILE lc_for.scad        FAIL_REGULAR_EXPRESSION DEFAULT)
parse_test(NAME paths         RULE pkg  FILE paths.scad         FAIL_REGULAR_EXPRESSION DEFAULT)
parse_test(NAME statement_for RULE pkg  FILE statement_for.scad FAIL_REGULAR_EXPRESSION DEFAULT)
parse_test(NAME statements    RULE pkg  FILE statements.scad    FAIL_REGULAR_EXPRESSION DEFAULT)
parse_test(NAME strings       RULE pkg  FILE strings.scad       FAIL_REGULAR_EXPRESSION DEFAULT)
parse_test(NAME unicode_id    RULE pkg  FILE unicode_id.scad    FAIL_REGULAR_EXPRESSION DEFAULT)
parse_test(NAME lt_gt         RULE pkg  FILE lt_gt.scad         FAIL_REGULAR_EXPRESSION DEFAULT)
parse_test(NAME modifiers     RULE pkg  FILE modifiers.scad     FAIL_REGULAR_EXPRESSION DEFAULT)
parse_test(NAME modules       RULE pkg  FILE modules.scad       FAIL_REGULAR_EXPRESSION DEFAULT)
parse_test(NAME openscad_conformance RULE pkg FILE openscad_conformance.scad FAIL_REGULAR_EXPRESSION DEFAULT)
parse_test(NAME uses          RULE pkg  FILE uses.scad          FAIL_REGULAR_EXPRESSION DEFAULT)
parse_test(NAME vars          RULE pkg  FILE vars.scad          FAIL_REGULAR_EXPRESSION DEFAULT)
parse_test(NAME vectors       RULE pkg  FILE vectors.scad       FAIL_REGULAR_EXPRESSION DEFAULT)

style_recon_test(STYLE SINGLE FILES style-single.anno)
style_recon_test(STYLE block
  FILES
    style-simple0.anno
    style-simple1.anno
    style-simple2.anno
    style-simple3.anno
)
style_recon_test(STYLE FINE   FILES style-fine.anno style-fine1.anno)
