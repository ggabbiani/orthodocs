# Writes the --help output of an executable as a Markdown page.
#
# This file is part of the 'OrthoDocs' (ODOX) project.
#
# Copyright © 2026, Giampiero Gabbiani (giampiero@gabbiani.org)
#
# SPDX-License-Identifier: GPL-3.0-or-later
#
# usage: cmake -DEXE=«executable» -DNAME=«command name» -DOUT=«page» -P HelpPage.cmake
#
# The page is versioned: it is rewritten only when its content changes, with
# '\n' line endings on every OS, so that a build leaves the working tree clean
# when the options are unchanged.

foreach(var EXE NAME OUT)
  if (NOT DEFINED ${var})
    message(FATAL_ERROR "HelpPage.cmake: ${var} not defined")
  endif()
endforeach()

execute_process(
  COMMAND "${EXE}" --help
  OUTPUT_VARIABLE help
  RESULT_VARIABLE result
)
if (NOT result EQUAL 0)
  message(FATAL_ERROR "HelpPage.cmake: '${EXE} --help' failed (${result})")
endif()

# no CR (Windows), no trailing blanks, no trailing empty lines
string(REPLACE "\r" "" help "${help}")
string(REGEX REPLACE "[ \t]+\n" "\n" help "${help}")
string(STRIP "${help}" help)

set(page "# ${NAME} options

The output of `${NAME} --help`, generated at every build: don't edit.

```text
${help}
```
")

if (EXISTS "${OUT}")
  file(READ "${OUT}" current)
else()
  set(current "")
endif()
if (NOT current STREQUAL page)
  file(WRITE "${OUT}" "${page}")
  message(STATUS "${OUT} updated")
endif()
