# CTest dashboard script for the Maven preset builds of the BSD Java workflows
# (.github/workflows/j.yml, fbsd_j.yml and nbsd_j.yml).
#
# The Maven presets set BUILD_TESTING to OFF, so their build trees have no
# dashboard targets and "ctest -D Experimental" cannot be used.  This script
# configures and builds a preset and submits both results to CDash; there are
# no tests to run.  The package step of the preset workflow is left to the
# caller (cpack --preset).
#
#   ctest -DPRESET=<preset> -DSITE=<site> -DBUILDNAME=<build name> \
#         -DSRC=<source dir> -DBIN=<binary dir of the preset> \
#         -S .github/scripts/ctest-maven-dashboard.cmake -VV
#
# Add -DSUBMIT_FAILURE=OFF for an attempt that the caller will repeat if it
# fails: a failed configure or build is then not submitted.

foreach (var PRESET SITE BUILDNAME SRC BIN)
  if (NOT DEFINED ${var} OR "${${var}}" STREQUAL "")
    message (FATAL_ERROR "${var} is not set")
  endif ()
endforeach ()

set (CTEST_SOURCE_DIRECTORY "${SRC}")
set (CTEST_BINARY_DIRECTORY "${BIN}")
set (CTEST_SITE "${SITE}")
set (CTEST_BUILD_NAME "${BUILDNAME}")

# Read by CTestConfig.cmake, which ctest_start loads from the source directory.
set (CTEST_DROP_SITE_INIT "my.cdash.org")
set (CTEST_DROP_LOCATION_INIT "/submit.php?project=HDF5")

# The Release presets turn HDF5_BUILD_DOC on, which warns where Doxygen is
# not installed; the Maven artifacts have no Doxygen documentation.  The
# presets also set variables for external (TGZ) zlib that these builds do not
# read, hence --no-warn-unused-cli.
set (CTEST_CONFIGURE_COMMAND
     "\"${CMAKE_COMMAND}\" -S \"${SRC}\" --preset ${PRESET} --fresh -DHDF5_BUILD_DOC:BOOL=OFF --no-warn-unused-cli"
)
set (CTEST_BUILD_COMMAND "\"${CMAKE_COMMAND}\" --build \"${BIN}\" --verbose")

file (MAKE_DIRECTORY "${BIN}")

ctest_start (Experimental)
ctest_configure (RETURN_VALUE configure_result)
set (build_result -1)
if (configure_result EQUAL 0)
  ctest_build (RETURN_VALUE build_result)
endif ()

if (NOT DEFINED SUBMIT_FAILURE)
  set (SUBMIT_FAILURE ON)
endif ()
if (SUBMIT_FAILURE OR build_result EQUAL 0)
  # A CDash outage should not fail the job.
  ctest_submit (RETURN_VALUE submit_result)
  if (NOT submit_result EQUAL 0)
    message (WARNING "CDash submission failed (${submit_result})")
  endif ()
else ()
  message (STATUS "Failed attempt not submitted to CDash")
endif ()

if (NOT configure_result EQUAL 0)
  message (FATAL_ERROR "configure failed (${configure_result})")
endif ()
if (NOT build_result EQUAL 0)
  message (FATAL_ERROR "build failed (${build_result})")
endif ()
