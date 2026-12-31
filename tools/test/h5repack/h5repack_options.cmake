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
# Runs h5repack on one file with options that the other tests do not use,
# and with invalid values of options. Only the exit code is checked.
#
# Arguments:
#   H5REPACK  - the h5repack program
#   EMULATOR  - the emulator to run the program with, if any
#   FILES_DIR - the directory with h5repack_layout.h5; the output file is
#               written there and removed
#

cmake_minimum_required (VERSION 3.26)

foreach (arg H5REPACK FILES_DIR)
  if (NOT ${arg})
    message (FATAL_ERROR "Require ${arg} to be defined")
  endif ()
endforeach ()

set (IN_FILE "${FILES_DIR}/h5repack_layout.h5")
set (OUT_FILE "${FILES_DIR}/h5repack_options_out.h5")
set (nerrors 0)

# Each case is the expected exit code and the options
set (test_cases
    # the order in which the objects are visited
    "0|-q creation_order -z descending"
    "0|-q name -z ascending"
    "1|-q bogus"
    "1|-z bogus"
    # the VOL connector and the file driver of the input and of the output file
    "0|--src-vol-name=native --dst-vol-name=native"
    "0|--src-vol-value=0 --dst-vol-value=0"
    "0|--src-vfd-name=sec2 --dst-vfd-name=sec2"
    "0|--src-vfd-value=0 --dst-vfd-value=0"
    "1|--src-vfd-name=bogus"
    "1|--dst-vol-name=bogus"
    # the version, the page buffer and the sizes of shared messages
    "0|-V"
    "0|-K 4096 -S PAGE -G 512"
    "0|-s 8:fill -s 8:pline -s 8:attr -s 8:dtype -s 8:dspace"
    "0|-s 20"
    "0|-a 8 -t 16"
    # a layout or filters for every dataset, reported with the verbose option
    "0|-v=2 -l CHUNK=20x10"
    "0|-v -l COMPA"
    "0|-v -l CONTI"
    "0|-v -f SHUF -f FLET -f NBIT"
    "0|-v -f dset1:SOFF=31,IN"
    "0|-v -f dset1,dset2:GZIP=1 -l dset1,dset2:CHUNK=20x10"
    "0|-v -l dset1:CHUNK=20x10x30"
    "0|-v -m 100 -f GZIP=1"
    "0|-n -X -W"
    # invalid filters, layouts and objects
    "1|-f SZIP"
    "1|-f SZIP=8"
    "1|-f SZIP=8,XX"
    "1|-f GZIP=10"
    "1|-f dset1:GZIP"
    "1|-v -f nosuch:GZIP=1"
    "1|-l dset1:CHUNK=0x10"
    "1|-u nosuchfile -b 512"
)

foreach (test_case ${test_cases})
  string (REGEX REPLACE "^([0-9]+)\\|(.*)$" "\\1" expected "${test_case}")
  string (REGEX REPLACE "^([0-9]+)\\|(.*)$" "\\2" options "${test_case}")
  separate_arguments (options UNIX_COMMAND "${options}")

  file (REMOVE "${OUT_FILE}")
  execute_process (
      COMMAND ${EMULATOR} ${H5REPACK} ${options} "${IN_FILE}" "${OUT_FILE}"
      RESULT_VARIABLE result
      OUTPUT_VARIABLE output
      ERROR_VARIABLE output
  )
  if (NOT "${result}" STREQUAL "${expected}")
    message (STATUS "FAILED: h5repack ${test_case} exited with ${result}:\n${output}")
    math (EXPR nerrors "${nerrors} + 1")
  endif ()
endforeach ()

file (REMOVE "${OUT_FILE}")

if (nerrors GREATER 0)
  message (FATAL_ERROR "${nerrors} h5repack option tests failed")
endif ()

message (STATUS "All h5repack option tests passed")
