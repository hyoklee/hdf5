#
# Copyright by The HDF Group.
# All rights reserved.
#
# This file is part of HDF5.  The full HDF5 copyright notice, including
# terms governing use, modification, and redistribution, is contained in
# the LICENSE file, which can be found at the root of the source code
# distribution tree, or in https://www.hdfgroup.org/licenses.
# If you do not have access to either file, you may request a copy from
# help@hdfgroup.org.
#
# Runs h5stat, h5diff, h5mkgrp, h5repart, h5copy, h5format_convert, h5dump,
# h5jam and h5unjam with options that their own tests do not use, and with
# invalid values of options. Only the exit code is checked.
#
# Arguments:
#   H5STAT, H5DIFF, H5MKGRP, H5REPART, H5COPY, H5FORMAT_CONVERT, H5DUMP,
#   H5JAM, H5UNJAM - the tools
#   EMULATOR  - the emulator to run the tools with, if any
#   FILES_DIR - the directory with the HDF5 test files of the tools
#   WORK_DIR  - a directory for the files that the tools write; it is
#               removed and created again
#

cmake_minimum_required (VERSION 3.26)

foreach (arg H5STAT H5DIFF H5MKGRP H5REPART H5COPY H5FORMAT_CONVERT H5DUMP H5JAM H5UNJAM FILES_DIR WORK_DIR)
  if (NOT ${arg})
    message (FATAL_ERROR "Require ${arg} to be defined")
  endif ()
endforeach ()

file (REMOVE_RECURSE "${WORK_DIR}")
file (MAKE_DIRECTORY "${WORK_DIR}")
file (COPY "${FILES_DIR}/h5repack_layout.h5" "${FILES_DIR}/tall.h5" DESTINATION "${WORK_DIR}")
file (WRITE "${WORK_DIR}/userblock.txt" "user block text\n")

set (STAT_FILE "${FILES_DIR}/h5stat_filters.h5")
set (DIFF_FILES "${FILES_DIR}/h5diff_basic1.h5 ${FILES_DIR}/h5diff_basic2.h5")
set (COPY_FILE "${FILES_DIR}/h5copytst.h5")
set (nerrors 0)

# Each case is the expected exit code, the tool and its arguments. The cases
# run in this order in WORK_DIR, and some use the files of earlier ones.
set (test_cases
    "0|H5STAT|-V"
    "0|H5STAT|-f -F -g -G -d -D -T -A -s -S ${STAT_FILE}"
    "0|H5STAT|-l 5 -m 10 -a 2 ${STAT_FILE}"
    "1|H5STAT|--links=0 ${STAT_FILE}"
    "1|H5STAT|--dims=0 ${STAT_FILE}"
    "1|H5STAT|--numattrs=-1 ${STAT_FILE}"
    "1|H5STAT|-E -o /nosuch ${STAT_FILE}"
    "0|H5STAT|--vfd-name=sec2 --vol-name=native ${STAT_FILE}"
    "0|H5STAT|--vfd-value=0 --vol-value=0 --vfd-info=x --vol-info= ${STAT_FILE}"
    "1|H5STAT|--vfd-name=bogus ${STAT_FILE}"
    "0|H5STAT|--page-buffer-size=8192 ${STAT_FILE}"
    "1|H5STAT|-Z ${STAT_FILE}"
    "1|H5STAT|"
    "1|H5STAT|nosuchfile.h5"

    "0|H5DIFF|-V"
    "1|H5DIFF|-r -c -N -d 0.1 -n 3 ${DIFF_FILES}"
    "1|H5DIFF|-v2 -p 0.5 --use-system-epsilon ${DIFF_FILES}"
    "1|H5DIFF|-v3 --follow-symlinks --no-dangling-links ${DIFF_FILES}"
    "1|H5DIFF|-q --exclude-path /g1 --exclude-attribute /g1/dset1 ${DIFF_FILES}"
    "1|H5DIFF|-S -v --vol-name-1=native --vol-name-2=native --vfd-name-1=sec2 --vfd-name-2=sec2 ${DIFF_FILES}"
    "1|H5DIFF|--vol-value-1=0 --vol-value-2=0 --vfd-value-1=0 --vfd-value-2=0 --vol-info-1= --vol-info-2= --vfd-info-1=x --vfd-info-2=x ${DIFF_FILES}"
    "1|H5DIFF|-d -1 ${DIFF_FILES}"
    "1|H5DIFF|-p -1 ${DIFF_FILES}"
    "1|H5DIFF|-n -1 ${DIFF_FILES}"
    "1|H5DIFF|-n u ${DIFF_FILES}"
    "1|H5DIFF|-d u ${DIFF_FILES}"
    "1|H5DIFF|-v9 ${DIFF_FILES}"
    "1|H5DIFF|--enable-error-stack=2 -c ${DIFF_FILES} /g1/dset1 /g1/dset2"
    "2|H5DIFF|--vfd-name-1=bogus ${DIFF_FILES}"
    "1|H5DIFF|${FILES_DIR}/h5diff_basic1.h5"
    "1|H5DIFF|--page-buffer-size=8192 ${DIFF_FILES}"

    "0|H5MKGRP|-V"
    "0|H5MKGRP|-h"
    "1|H5MKGRP|mkgrp1.h5"
    "0|H5MKGRP|-l -p -v mkgrp1.h5 /a/b/c /d"
    "1|H5MKGRP|-l -v mkgrp1.h5 /a/b/c"
    "0|H5MKGRP|--vfd-name=sec2 --vol-name=native -p mkgrp2.h5 /x/y"
    "0|H5MKGRP|--vfd-value=0 --vol-value=0 --vfd-info=x --vol-info= mkgrp3.h5 /x"
    "1|H5MKGRP|--vfd-name=bogus mkgrp4.h5 /x"
    "1|H5MKGRP|--vol-name=bogus mkgrp5.h5 /x"
    "1|H5MKGRP|mkgrp6.h5 /nosuch/x"
    "1|H5MKGRP|-Q mkgrp7.h5 /x"

    "0|H5REPART|-V"
    "1|H5REPART|"
    "0|H5REPART|-v -b 4k -m 8k h5repack_layout.h5 family_%05d.h5"
    "0|H5REPART|-v -family_to_sec2 family_%05d.h5 single1.h5"
    "0|H5REPART|-v -family_to_single family_%05d.h5 single2.h5"
    "0|H5REPART|-b 1m -m 1g family_%05d.h5 family2_%05d.h5"
    "1|H5REPART|-m 1b family_%05d.h5 family3_%05d.h5"
    "1|H5REPART|-b 10x family_%05d.h5 family3_%05d.h5"
    "1|H5REPART|-Q h5repack_layout.h5 other.h5"
    "1|H5REPART|nosuch.h5 other.h5"
    "1|H5REPART|h5repack_layout.h5"

    "0|H5COPY|-V"
    "0|H5COPY|-h"
    "1|H5COPY|"
    "0|H5COPY|-v -f shallow -i ${COPY_FILE} -o copy1.h5 -s /grp_dsets -d /g1"
    "0|H5COPY|-v -f soft -f ext -f ref -f noattr -f allflags -i ${COPY_FILE} -o copy2.h5 -s /grp_dsets -d /g2"
    "1|H5COPY|-f bogus -i ${COPY_FILE} -o copy3.h5 -s /grp_dsets -d /g"
    "1|H5COPY|-i ${COPY_FILE} -o copy3.h5 -s /nosuch -d /g"
    "1|H5COPY|-i ${COPY_FILE} -o copy3.h5 -s /grp_dsets"
    "1|H5COPY|-i ${COPY_FILE} -o copy3.h5 -d /g"
    "1|H5COPY|-o copy3.h5 -s /grp_dsets -d /g"
    "1|H5COPY|-i nosuch.h5 -o copy3.h5 -s /grp_dsets -d /g"
    "1|H5COPY|-E -i ${COPY_FILE} -s /grp_dsets -d /g"
    "1|H5COPY|-v -i ${COPY_FILE} -o copy4.h5 -s /grp_dsets -d /nosuch/g"

    "0|H5FORMAT_CONVERT|-V"
    "0|H5FORMAT_CONVERT|-h"
    "1|H5FORMAT_CONVERT|"
    "0|H5FORMAT_CONVERT|-n -v h5repack_layout.h5"
    "0|H5FORMAT_CONVERT|-n -v -d /dset1 h5repack_layout.h5"
    "1|H5FORMAT_CONVERT|-n -d /nosuch h5repack_layout.h5"
    "1|H5FORMAT_CONVERT|-E nosuch.h5"

    "0|H5DUMP|-V"
    "0|H5DUMP|-i tall.h5"
    "0|H5DUMP|--vol-value=0 --vfd-value=0 tall.h5"
    "0|H5DUMP|--vol-name=native --vol-info= --vfd-name=sec2 --vfd-info=x tall.h5"
    "1|H5DUMP|--vol-name=bogus tall.h5"
    "1|H5DUMP|--vfd-name=bogus tall.h5"
    "1|H5DUMP|--bogus-option tall.h5"
    "0|H5DUMP|-m %g --lformat=%Lg -w 0 ${FILES_DIR}/tcomplex.h5"
    "0|H5DUMP|-m %g -w 0 ${FILES_DIR}/tldouble.h5"
    "0|H5DUMP|-m %a,%ai ${FILES_DIR}/tcomplex.h5"
    "0|H5DUMP|-w 0 -y -e ${FILES_DIR}/tstr.h5"
    "0|H5DUMP|-w 0 -r -R ${FILES_DIR}/tdatareg.h5"
    "0|H5DUMP|-p -A 0 ${FILES_DIR}/h5repack_attr_refs.h5"
    "1|H5DUMP|-B -M 0,1 -N /nosuch tall.h5"
    "1|H5DUMP|-d /nosuch -g /nosuch -a /nosuch -t /nosuch -l /nosuch tall.h5"
    "0|H5DUMP|--vds-view-first-missing --vds-gap-size=2 ${FILES_DIR}/vds/1_vds.h5"
    "0|H5DUMP|-O dump1.ddl -o dump1.txt tall.h5"
    "0|H5DUMP|-O -o dump2.txt -y tall.h5"
    "0|H5DUMP|-x -u -D http://x/y.dtd tall.h5"
    "0|H5DUMP|-x -X ns: tall.h5"
    "0|H5DUMP|-d /g1/g1.1/dset1.1.1 -s 0,0 -S 2,2 -c 2,2 -k 1,1 tall.h5"
    "0|H5DUMP|-d /g1/g1.1/dset1.1.1 -s 100,100 tall.h5"
    "1|H5DUMP|-d /g1/g1.1/dset1.1.1 -s 0 -c 1,1,1 tall.h5"
    "0|H5DUMP|-n 1 tall.h5"
    "0|H5DUMP|-f sec2 tall.h5"
    "1|H5DUMP|-f bogus tall.h5"
    "1|H5DUMP|-E=2 nosuch.h5"
    "0|H5DUMP|--page-buffer-size=8192 tall.h5"

    "0|H5JAM|-V"
    "0|H5JAM|-h"
    "1|H5JAM|--bogus"
    "0|H5JAM|-i tall.h5 -u userblock.txt -o jam1.h5"
    "0|H5JAM|-i jam1.h5 -u userblock.txt -o jam2.h5 --clobber"
    "0|H5JAM|-i jam1.h5 -u userblock.txt"
    "1|H5JAM|-i nosuch.h5 -u userblock.txt -o jam3.h5"
    "1|H5JAM|-i tall.h5 -u nosuch.txt -o jam3.h5"
    "1|H5JAM|-i tall.h5 -o jam3.h5"
    "1|H5JAM|-u userblock.txt"
    "1|H5JAM|-i userblock.txt -u userblock.txt -o jam4.h5"

    "0|H5UNJAM|-V"
    "0|H5UNJAM|-h"
    "1|H5UNJAM|--bogus"
    "0|H5UNJAM|-i jam1.h5 -u unjam1.txt -o unjam1.h5"
    "0|H5UNJAM|-i jam1.h5 -o unjam2.h5"
    "0|H5UNJAM|-i tall.h5 -u unjam3.txt -o unjam3.h5"
    "1|H5UNJAM|-i nosuch.h5 -o unjam4.h5"
    "1|H5UNJAM|-u unjam5.txt"
    "1|H5UNJAM|-i userblock.txt -o unjam6.h5"
)

foreach (test_case ${test_cases})
  string (REGEX REPLACE "^([0-9]+)\\|([A-Z0-9_]+)\\|(.*)$" "\\1" expected "${test_case}")
  string (REGEX REPLACE "^([0-9]+)\\|([A-Z0-9_]+)\\|(.*)$" "\\2" tool "${test_case}")
  string (REGEX REPLACE "^([0-9]+)\\|([A-Z0-9_]+)\\|(.*)$" "\\3" arguments "${test_case}")
  separate_arguments (arguments UNIX_COMMAND "${arguments}")

  execute_process (
      COMMAND ${EMULATOR} ${${tool}} ${arguments}
      WORKING_DIRECTORY "${WORK_DIR}"
      RESULT_VARIABLE result
      OUTPUT_VARIABLE output
      ERROR_VARIABLE output
  )
  if (NOT "${result}" STREQUAL "${expected}")
    message (STATUS "FAILED: ${test_case} exited with ${result}:\n${output}")
    math (EXPR nerrors "${nerrors} + 1")
  endif ()
endforeach ()

if (nerrors GREATER 0)
  message (FATAL_ERROR "${nerrors} tool option tests failed")
endif ()

file (REMOVE_RECURSE "${WORK_DIR}")
message (STATUS "All tool option tests passed")
