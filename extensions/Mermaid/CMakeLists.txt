# if (${CMAKE_VERSION} VERSION_GREATER_EQUAL "3.12.0")
#   cmake_policy(SET CMP0074 NEW)
# endif()

# set(WRITER_INCS
#   src
#   ${PROJECT_SOURCE_DIR}/src
# )
# set(WRITER_LIBS indicators::indicators spdlog::spdlog)

# if (ODOX_LANGUAGE_SCAD)
#   list(APPEND WRITER_INCS ${PROJECT_SOURCE_DIR}/extensions/${LANGUAGE}/include)
# endif()

set(_lib_ Mermaid)
cmake_print_variables(_lib_)

add_library(${_lib_} STATIC
  # src/mermaid/graph.cpp
  src/mermaid/extension.cpp
)
set_target_properties(${_lib_}
  PROPERTIES
    POSITION_INDEPENDENT_CODE ${ODOX_SHARED_LIBS}
)
add_library(graph::mermaid ALIAS ${_lib_})
target_include_directories(${_lib_}
  PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
  # PRIVATE # library dependencies
  #   ${WRITER_INCS}
  #   ${Boost_INCLUDE_DIRS}
)
target_link_libraries(${_lib_}
  PUBLIC # clients and library dependencies
    commons
)
