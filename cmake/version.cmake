# Writes ${OUT} with ROADKILL_VERSION from git describe ("dev" without git), only when it changed:
# run at every build (CMakeLists.txt, roadkill_version), so the log's first line names the commit.
execute_process(COMMAND git describe --tags --always --dirty WORKING_DIRECTORY ${SRC}
    OUTPUT_VARIABLE v OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
if(NOT v)
    set(v dev)
endif()
set(text "#define ROADKILL_VERSION \"${v}\"\n")
if(EXISTS ${OUT})
    file(READ ${OUT} old)
endif()
if(NOT old STREQUAL text)
    file(WRITE ${OUT} "${text}")
endif()
