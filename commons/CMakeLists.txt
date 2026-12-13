project(commons_prj VERSION ${GIT_BRANCH_VERSION} LANGUAGES CXX)

file(TO_NATIVE_PATH "${CMAKE_INSTALL_DATADIR}"      __native_install_datadir__)
file(TO_NATIVE_PATH "${CMAKE_INSTALL_FULL_DATADIR}" __native_install_full_datadir__)
configure_file(config.h.in include/commons/config.h @ONLY)
# the commit and the build version (release or development), generated at
# every build: the version X.Y.Z comes from the configure
git_commit_header(
  TARGET            odox_version_commit
  OUTPUT            "${CMAKE_CURRENT_BINARY_DIR}/include/commons/version_commit.h"
  MACRO             ODOX_VERSION_COMMIT
  VERSION_MACRO     ODOX_BUILD_VERSION
  VERSION           "${PROJECT_VERSION}"
  WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
)

###############################################################################
# Jason resources from github spdx
set(SPDX_LICENSES_JSON licenses.json)
file(DOWNLOAD
  https://raw.githubusercontent.com/spdx/license-list-data/main/json/licenses.json
  "${ODOX_ABS_BUILD_DATADIR}/${SPDX_LICENSES_JSON}"
)
set(SPDX_EXCEPTIONS_JSON exceptions.json)
file(DOWNLOAD
  https://raw.githubusercontent.com/spdx/license-list-data/main/json/exceptions.json
  "${ODOX_ABS_BUILD_DATADIR}/${SPDX_EXCEPTIONS_JSON}"
)

install(
  FILES
    "${ODOX_ABS_BUILD_DATADIR}/${SPDX_LICENSES_JSON}"
    "${ODOX_ABS_BUILD_DATADIR}/${SPDX_EXCEPTIONS_JSON}"
  TYPE DATA
  COMPONENT runtime
)
configure_file(spdx_config.h.in include/commons/spdx_config.h @ONLY)

# builds spdx parser
add_subdirectory(spdx)

add_library(commons STATIC
  # $<$<BOOL:${ODOX_DOT_GRAPH}>:src/dgraph.cpp>
  src/dgraph.cpp
  src/document.cpp
  src/exceptions.cpp
  src/extensions.cpp
  src/globals.cpp
  src/spdx.cpp
  src/utils.cpp
)
set_target_properties(commons
  PROPERTIES
    POSITION_INDEPENDENT_CODE ${ODOX_SHARED_LIBS}
)
# src/globals.cpp includes the generated commons/version_commit.h
add_dependencies(commons odox_version_commit)
target_include_directories(commons
  PUBLIC
    $<INSTALL_INTERFACE:include>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}/include>
  PRIVATE
    src
)
target_link_libraries(commons
  PUBLIC
    indicators::indicators
    nlohmann_json::nlohmann_json
    spdlog::spdlog
    spdx::parser
    # cpp::trace
  PRIVATE
    $<$<PLATFORM_ID:Windows>:utf8cpp::utf8cpp>
)

if (ODOX_TESTS)
  add_subdirectory(tests)
endif()
