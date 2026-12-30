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
# Runs h5import on binary data with every datatype it knows, given in each
# of the three ways it accepts: a configuration file with keywords, a
# configuration file that is the output of h5dump, and command-line options.
# Each output file is checked with h5dump.
#
# Arguments:
#   H5IMPORT  - the h5import program
#   H5DUMP    - the h5dump program
#   EMULATOR  - the emulator to run the programs with, if any
#   WORK_DIR  - an existing directory for the files of the test
#

cmake_minimum_required (VERSION 3.26)

foreach (arg H5IMPORT H5DUMP WORK_DIR)
  if (NOT ${arg})
    message (FATAL_ERROR "Require ${arg} to be defined")
  endif ()
endforeach ()

set (DATA_FILE "${WORK_DIR}/types_data.bin")
set (CONF_FILE "${WORK_DIR}/types_config.txt")
set (OUT_FILE "${WORK_DIR}/types_out.h5")
set (nerrors 0)

# Every byte of the data is the same, so a number has the same value in
# either byte order. These are the values that h5dump prints for a number
# of each class and size.
file (WRITE "${DATA_FILE}" "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA")
set (VALUE_IN8 "65")
set (VALUE_IN16 "16705")
set (VALUE_IN32 "1094795585")
set (VALUE_IN64 "4702111234474983745")
set (VALUE_FP32 "12.0784")
set (VALUE_FP64 "2.26163e+06")

macro (FAIL_TEST name reason)
  message (STATUS "*FAILED* ${name}: ${reason}")
  math (EXPR nerrors "${nerrors} + 1")
endmacro ()

# Runs h5import with the given arguments, which must succeed, and h5dump on
# its output file. The output of h5dump must contain each text in ARGN that
# is not empty.
macro (IMPORT_PASSES name import_args)
  file (REMOVE "${OUT_FILE}")
  execute_process (
      COMMAND ${EMULATOR} ${H5IMPORT} ${import_args} -o "${OUT_FILE}"
      RESULT_VARIABLE import_result
      OUTPUT_VARIABLE import_output
      ERROR_VARIABLE import_output
  )
  if (NOT import_result EQUAL "0")
    FAIL_TEST ("${name}" "h5import returned ${import_result}: ${import_output}")
  else ()
    execute_process (
        COMMAND ${EMULATOR} ${H5DUMP} "${OUT_FILE}"
        RESULT_VARIABLE dump_result
        OUTPUT_VARIABLE dump_output
        ERROR_VARIABLE dump_error
    )
    if (NOT dump_result EQUAL "0")
      FAIL_TEST ("${name}" "h5dump returned ${dump_result}: ${dump_error}")
    else ()
      foreach (text ${ARGN})
        string (FIND "${dump_output}" "${text}" position)
        if (position EQUAL "-1")
          FAIL_TEST ("${name}" "\"${text}\" is not in the output of h5dump:\n${dump_output}")
        endif ()
      endforeach ()
    endif ()
  endif ()
endmacro ()

# Runs h5import with the given arguments, which must fail with the given message.
macro (IMPORT_FAILS name import_args message)
  file (REMOVE "${OUT_FILE}")
  execute_process (
      COMMAND ${EMULATOR} ${H5IMPORT} ${import_args}
      RESULT_VARIABLE import_result
      OUTPUT_VARIABLE import_output
      ERROR_VARIABLE import_output
  )
  if (import_result EQUAL "0")
    FAIL_TEST ("${name}" "h5import did not fail")
  else ()
    string (FIND "${import_output}" "${message}" position)
    if (position EQUAL "-1")
      FAIL_TEST ("${name}" "\"${message}\" is not in the output of h5import:\n${import_output}")
    endif ()
  endif ()
endmacro ()

# Writes a configuration file like the output of h5dump for a dataset of two
# numbers of the given datatype.
macro (WRITE_DUMP_CONFIG datatype)
  file (WRITE "${CONF_FILE}"
"HDF5 \"types.h5\" {
DATASET \"/dset\" {
   DATATYPE  ${datatype}
   DATASPACE  SIMPLE { ( 2 ) / ( 2 ) }
   DATA {
   }
}
}
")
endmacro ()

set (CONFIG_ARGS "${DATA_FILE}" -c "${CONF_FILE}")

#-----------------------------------------------------------------------------
# A configuration file with keywords
#-----------------------------------------------------------------------------
foreach (class IN ITEMS IN UIN FP)
  if (class STREQUAL "FP")
    set (sizes 32 64)
    set (arch "IEEE")
    set (type_prefix "H5T_IEEE_F")
  elseif (class STREQUAL "IN")
    set (sizes 8 16 32 64)
    set (arch "STD")
    set (type_prefix "H5T_STD_I")
  else ()
    set (sizes 8 16 32 64)
    set (arch "STD")
    set (type_prefix "H5T_STD_U")
  endif ()

  foreach (size ${sizes})
    if (class STREQUAL "FP")
      set (value "${VALUE_FP${size}}")
    else ()
      set (value "${VALUE_IN${size}}")
    endif ()
    set (config
"PATH /dset
INPUT-CLASS ${class}
INPUT-SIZE ${size}
RANK 1
DIMENSION-SIZES 2
OUTPUT-CLASS ${class}
OUTPUT-SIZE ${size}
")

    # The native type, in the native byte order
    file (WRITE "${CONF_FILE}" "${config}OUTPUT-ARCHITECTURE NATIVE\n")
    IMPORT_PASSES ("${class} ${size} NATIVE" "${CONFIG_ARGS}" "(0): ${value}, ${value}")

    # The native type and the type of the standard, in each byte order
    foreach (order BE LE)
      foreach (out_arch NATIVE ${arch})
        file (WRITE "${CONF_FILE}" "${config}OUTPUT-ARCHITECTURE ${out_arch}\nOUTPUT-BYTE-ORDER ${order}\n")
        if (class STREQUAL "IN" AND size EQUAL 8 AND out_arch STREQUAL "NATIVE")
          # h5import uses the native char, which is unsigned on some systems
          set (expected_type "8${order}")
        else ()
          set (expected_type "DATATYPE  ${type_prefix}${size}${order}")
        endif ()
        IMPORT_PASSES ("${class} ${size} ${out_arch} ${order}" "${CONFIG_ARGS}"
            "${expected_type}" "(0): ${value}, ${value}")
      endforeach ()
    endforeach ()
  endforeach ()
endforeach ()

#-----------------------------------------------------------------------------
# A configuration file that is the output of h5dump
#-----------------------------------------------------------------------------
foreach (size 8 16 32 64)
  foreach (order BE LE)
    foreach (sign I U)
      WRITE_DUMP_CONFIG ("H5T_STD_${sign}${size}${order}")
      IMPORT_PASSES ("H5T_STD_${sign}${size}${order}" "${CONFIG_ARGS}"
          "DATATYPE  H5T_STD_${sign}${size}${order}" "(0): ${VALUE_IN${size}}, ${VALUE_IN${size}}")
    endforeach ()
  endforeach ()
endforeach ()

foreach (size 32 64)
  foreach (order BE LE)
    WRITE_DUMP_CONFIG ("H5T_IEEE_F${size}${order}")
    IMPORT_PASSES ("H5T_IEEE_F${size}${order}" "${CONFIG_ARGS}"
        "DATATYPE  H5T_IEEE_F${size}${order}" "(0): ${VALUE_FP${size}}, ${VALUE_FP${size}}")
  endforeach ()
endforeach ()

# The size and the byte order of these depend on the platform
foreach (datatype SCHAR UCHAR SHORT USHORT INT UINT LONG ULONG LLONG ULLONG FLOAT DOUBLE)
  WRITE_DUMP_CONFIG ("H5T_NATIVE_${datatype}")
  IMPORT_PASSES ("H5T_NATIVE_${datatype}" "${CONFIG_ARGS}" "DATASET \"dset\"" "DATASPACE  SIMPLE { ( 2 ) / ( 2 ) }")
endforeach ()

foreach (datatype H5T_VAX_F32 H5T_VAX_F64)
  WRITE_DUMP_CONFIG ("${datatype}")
  IMPORT_PASSES ("${datatype}" "${CONFIG_ARGS}" "DATASET \"dset\"" "DATASPACE  SIMPLE { ( 2 ) / ( 2 ) }")
endforeach ()

# Floating-point numbers of less than 32 bits are known types, but h5import
# cannot read them
foreach (datatype H5T_IEEE_F16BE H5T_IEEE_F16LE H5T_FLOAT_BFLOAT16BE H5T_FLOAT_BFLOAT16LE H5T_FLOAT_F8E4M3
    H5T_FLOAT_F8E5M2 H5T_FLOAT_F6E2M3 H5T_FLOAT_F6E3M2 H5T_FLOAT_F4E2M1)
  WRITE_DUMP_CONFIG ("${datatype}")
  IMPORT_FAILS ("${datatype}" "${CONFIG_ARGS};-o;${OUT_FILE}" "Invalid storage size for float input data.")
endforeach ()

# Classes that h5import cannot import, and a type that does not exist
foreach (datatype H5T_STD_B8BE H5T_STD_B8LE H5T_STD_B16BE H5T_STD_B16LE H5T_STD_B32BE H5T_STD_B32LE
    H5T_STD_B64BE H5T_STD_B64LE H5T_OPAQUE H5T_COMPOUND H5T_NO_SUCH_TYPE)
  WRITE_DUMP_CONFIG ("${datatype}")
  IMPORT_FAILS ("${datatype}" "${CONFIG_ARGS};-o;${OUT_FILE}" "Invalid value for input class.")
endforeach ()

#-----------------------------------------------------------------------------
# Command-line options in place of a configuration file
#-----------------------------------------------------------------------------
IMPORT_PASSES ("options, 16-bit unsigned" "${DATA_FILE};-dims;2,2;-path;/group/dset;-type;UIN;-size;16"
    "GROUP \"group\"" "DATASET \"dset\"" "DATASPACE  SIMPLE { ( 2, 2 ) / ( 2, 2 ) }"
    "(0,0): ${VALUE_IN16}, ${VALUE_IN16}")
IMPORT_PASSES ("options, 64-bit float" "${DATA_FILE};-d;2;-p;dset;-t;FP;-s;64"
    "DATASET \"dset\"" "(0): ${VALUE_FP64}, ${VALUE_FP64}")

IMPORT_FAILS ("no arguments" "" "Invalid number of arguments")
IMPORT_FAILS ("unknown option" "${DATA_FILE};-unknown;2;-o;${OUT_FILE}" "Illegal argument: -unknown")
IMPORT_FAILS ("no data file" "${WORK_DIR}/types_no_such_file.bin;-d;2;-t;IN;-s;8;-o;${OUT_FILE}" "types_no_such_file.bin")
IMPORT_FAILS ("no configuration file" "${DATA_FILE};-c;${WORK_DIR}/types_no_such_file.txt;-o;${OUT_FILE}"
    "types_no_such_file.txt")

#-----------------------------------------------------------------------------
# Text data, and data files that are too short
#-----------------------------------------------------------------------------
set (TEXT_FILE "${WORK_DIR}/types_data.txt")
set (SHORT_FILE "${WORK_DIR}/types_short.bin")
set (SHORT_TEXT_FILE "${WORK_DIR}/types_short.txt")
file (WRITE "${TEXT_FILE}" "1 2\n3 4\n")
file (WRITE "${SHORT_FILE}" "A")
file (WRITE "${SHORT_TEXT_FILE}" "1\n")

foreach (class IN ITEMS IN UIN FP TEXTIN TEXTUIN TEXTFP TEXTFPE)
  if (class MATCHES "FP")
    set (sizes 32 64)
  else ()
    set (sizes 8 16 32 64)
  endif ()
  if (class MATCHES "^TEXT")
    set (short_file "${SHORT_TEXT_FILE}")
  else ()
    set (short_file "${SHORT_FILE}")
  endif ()

  foreach (size ${sizes})
    file (WRITE "${CONF_FILE}" "PATH /dset\nINPUT-CLASS ${class}\nINPUT-SIZE ${size}\nRANK 2\nDIMENSION-SIZES 2 2\n")

    # Four numbers as text
    if (class MATCHES "^TEXT")
      IMPORT_PASSES ("${class} ${size}" "${TEXT_FILE};-c;${CONF_FILE}" "(0,0): 1, 2," "(1,0): 3, 4")
    endif ()

    # A data file with less than four numbers
    IMPORT_FAILS ("${class} ${size}, short data file" "${short_file};-c;${CONF_FILE};-o;${OUT_FILE}" "")
  endforeach ()

  # A size that no number has
  file (WRITE "${CONF_FILE}" "PATH /dset\nINPUT-CLASS ${class}\nINPUT-SIZE 24\nRANK 2\nDIMENSION-SIZES 2 2\n")
  IMPORT_FAILS ("${class} 24" "${DATA_FILE};-c;${CONF_FILE};-o;${OUT_FILE}" "")
endforeach ()
file (REMOVE "${TEXT_FILE}" "${SHORT_FILE}" "${SHORT_TEXT_FILE}")

#-----------------------------------------------------------------------------
# Configuration files that are not complete or not valid
#-----------------------------------------------------------------------------

# Runs h5import with the configuration file, which may or may not be valid:
# h5import must end with success or with failure, and not be stopped by a
# signal or run on.
macro (IMPORT_ENDS name)
  file (REMOVE "${OUT_FILE}")
  execute_process (
      COMMAND ${EMULATOR} ${H5IMPORT} ${CONFIG_ARGS} -o "${OUT_FILE}"
      RESULT_VARIABLE import_result
      OUTPUT_VARIABLE import_output
      ERROR_VARIABLE import_output
      TIMEOUT 60
  )
  if (NOT import_result MATCHES "^[01]$")
    FAIL_TEST ("${name}" "h5import ended with ${import_result}: ${import_output}")
  endif ()
endmacro ()

# Each keyword and a value for it. The first nine make a complete file.
set (keywords
    "PATH /dset"
    "INPUT-CLASS IN"
    "INPUT-SIZE 16"
    "RANK 2"
    "DIMENSION-SIZES 2 2"
    "OUTPUT-CLASS IN"
    "OUTPUT-SIZE 16"
    "OUTPUT-ARCHITECTURE STD"
    "OUTPUT-BYTE-ORDER BE"
    "INPUT-BYTE-ORDER LE"
    "CHUNKED-DIMENSION-SIZES 1 2"
    "MAXIMUM-DIMENSIONS -1 2"
    "COMPRESSION-TYPE GZIP"
    "COMPRESSION-PARAM 6"
    "EXTERNAL-STORAGE types_external.bin"
)
set (complete_config "")
foreach (index RANGE 0 8)
  list (GET keywords ${index} line)
  string (APPEND complete_config "${line}\n")
endforeach ()

file (WRITE "${CONF_FILE}" "${complete_config}")
IMPORT_PASSES ("keywords" "${CONFIG_ARGS}" "DATATYPE  H5T_STD_I16BE"
    "(0,0): ${VALUE_IN16}, ${VALUE_IN16}")

foreach (line ${keywords})
  string (REGEX REPLACE " .*" "" keyword "${line}")

  # A keyword that is there twice
  file (WRITE "${CONF_FILE}" "${complete_config}${line}\n${line}\n")
  IMPORT_FAILS ("${keyword} twice" "${CONFIG_ARGS};-o;${OUT_FILE}" "${keyword} keyword appears twice")

  # A keyword without a value, at the end of the file
  string (REPLACE "${line}\n" "" other_lines "${complete_config}")
  file (WRITE "${CONF_FILE}" "${other_lines}${keyword}\n")
  IMPORT_FAILS ("${keyword} without a value" "${CONFIG_ARGS};-o;${OUT_FILE}" "rror")
endforeach ()

# A keyword that is not one
file (WRITE "${CONF_FILE}" "${complete_config}NO-SUCH-KEYWORD 1\n")
IMPORT_FAILS ("unknown keyword" "${CONFIG_ARGS};-o;${OUT_FILE}" "rror")

# The dimensions before the rank, and the chunk dimensions before the dimensions
file (WRITE "${CONF_FILE}" "PATH /dset\nINPUT-CLASS IN\nINPUT-SIZE 16\nDIMENSION-SIZES 2 2\nRANK 2\n")
IMPORT_FAILS ("dimensions before rank" "${CONFIG_ARGS};-o;${OUT_FILE}"
    "DIMENSION-SIZES cannot appear before RANK is provided.")
file (WRITE "${CONF_FILE}" "PATH /dset\nINPUT-CLASS IN\nINPUT-SIZE 16\nRANK 2\nCHUNKED-DIMENSION-SIZES 1 2\nDIMENSION-SIZES 2 2\n")
IMPORT_FAILS ("chunk dimensions before dimensions" "${CONFIG_ARGS};-o;${OUT_FILE}"
    "CHUNKED-DIMENSION-SIZES cannot appear before DIMENSION-SIZES are provided.")

# Files in the form of h5dump output, for a dataset of numbers with every
# section that h5dump prints and for a dataset of strings, cut short after
# each word
set (dump_numbers
"HDF5 \"types.h5\" {
DATASET \"/dset\" {
   DATATYPE  H5T_STD_I32LE
   DATASPACE  SIMPLE { ( 2, 3 ) / ( H5S_UNLIMITED, 3 ) }
   STORAGE_LAYOUT {
      CHUNKED ( 1, 3 )
      SIZE 24
   }
   FILTERS {
      COMPRESSION DEFLATE { LEVEL 6 }
   }
   FILLVALUE {
      FILL_TIME H5D_FILL_TIME_IFSET
      VALUE  H5D_FILL_VALUE_DEFAULT
   }
   ALLOCATION_TIME {
      H5D_ALLOC_TIME_INCR
   }
   SUBSET {
      START ( 0, 0 );
      STRIDE ( 1, 1 );
      COUNT ( 2, 3 );
      BLOCK ( 1, 1 );
   }
   DATA {
   }
}
}
")
set (dump_strings
"HDF5 \"types.h5\" {
DATASET \"/dset\" {
   DATATYPE  H5T_STRING {
      STRSIZE 4;
      STRPAD H5T_STR_NULLTERM;
      CSET H5T_CSET_ASCII;
      CTYPE H5T_C_S1;
   }
   DATASPACE  SIMPLE { ( 2 ) / ( 2 ) }
   DATA {
   }
}
}
")
foreach (dump_config dump_numbers dump_strings)
  # The words of the file. A semicolon ends a word in the file and separates
  # the items of a list, so it is replaced while the words are in a list.
  string (REPLACE ";" "<semicolon>" words "${${dump_config}}")
  string (REGEX REPLACE "[ \n]+" ";" words "${words}")
  list (LENGTH words nwords)
  math (EXPR last "${nwords} - 1")
  set (config "")
  foreach (index RANGE 0 ${last})
    list (GET words ${index} word)
    if (NOT word STREQUAL "")
      string (REPLACE "<semicolon>" ";" word "${word}")
      string (APPEND config "${word}\n")
      file (WRITE "${CONF_FILE}" "${config}")
      IMPORT_ENDS ("${dump_config}, first ${index} words")
    endif ()
  endforeach ()
endforeach ()
file (REMOVE "${WORK_DIR}/types_external.bin")

# The help text
execute_process (
    COMMAND ${EMULATOR} ${H5IMPORT} -h
    RESULT_VARIABLE import_result
    OUTPUT_VARIABLE import_output
    ERROR_VARIABLE import_error
)
if (NOT import_result EQUAL "0")
  FAIL_TEST ("help" "h5import returned ${import_result}")
endif ()
foreach (text "<infile> -c[onfig] <configfile>" "INPUT-CLASS" "OUTPUT-ARCHITECTURE" "COMPRESSION-PARAM" "EXTERNAL-STORAGE")
  string (FIND "${import_output}" "${text}" position)
  if (position EQUAL "-1")
    FAIL_TEST ("help" "\"${text}\" is not in the help text")
  endif ()
endforeach ()

file (REMOVE "${DATA_FILE}" "${CONF_FILE}" "${OUT_FILE}")

if (nerrors GREATER 0)
  message (FATAL_ERROR "${nerrors} h5import datatype tests failed")
endif ()
message (STATUS "All h5import datatype tests passed")
