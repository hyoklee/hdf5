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
# Runs h5dump with binary output (-b) on files with datasets of every
# datatype class, in each of the four byte orders that the option accepts.
# h5dump must succeed and must write the binary file.
#
# Arguments:
#   H5DUMP    - the h5dump program
#   EMULATOR  - the emulator to run the program with, if any
#   FILES_DIR - the directory with the HDF5 test files; the binary file is
#               written there and removed
#

cmake_minimum_required (VERSION 3.26)

foreach (arg H5DUMP FILES_DIR)
  if (NOT ${arg})
    message (FATAL_ERROR "Require ${arg} to be defined")
  endif ()
endforeach ()

set (BIN_FILE "${FILES_DIR}/h5dump_binary_types.bin")
set (nerrors 0)

# Files with integer, floating-point, string, compound, array,
# variable-length, reference and complex number data
set (test_files
    tall.h5
    tarray1.h5
    tarray4.h5
    tcomplex.h5
    tcompound.h5
    tcompound_complex.h5
    tdatareg.h5
    tfloat16.h5
    tfloat8.h5
    tintsattrs.h5
    tldouble.h5
    tnestedcomp.h5
    trefer_obj.h5
    trefer_reg.h5
    tscalarstring.h5
    tstr.h5
    tvldtypes1.h5
    tvldtypes4.h5
    tvlstr.h5
)

foreach (test_file ${test_files})
  foreach (order LE BE NATIVE FILE)
    file (REMOVE "${BIN_FILE}")
    execute_process (
        COMMAND ${EMULATOR} ${H5DUMP} -b ${order} -o "${BIN_FILE}" "${FILES_DIR}/${test_file}"
        RESULT_VARIABLE dump_result
        OUTPUT_VARIABLE dump_output
        ERROR_VARIABLE dump_error
    )
    if (NOT dump_result EQUAL "0")
      message (STATUS "*FAILED* ${test_file} -b ${order}: h5dump returned ${dump_result}: ${dump_error}")
      math (EXPR nerrors "${nerrors} + 1")
    elseif (NOT EXISTS "${BIN_FILE}")
      message (STATUS "*FAILED* ${test_file} -b ${order}: h5dump wrote no binary file")
      math (EXPR nerrors "${nerrors} + 1")
    endif ()
  endforeach ()
endforeach ()

file (REMOVE "${BIN_FILE}")

if (nerrors GREATER 0)
  message (FATAL_ERROR "${nerrors} h5dump binary output tests failed")
endif ()

message (STATUS "All h5dump binary output tests passed")
