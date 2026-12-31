# CMake configuration for building and testing miscellaneous HDF5 tool test executables
# Adds test binaries for h5clear, h5repart, and clear_open_chk, with proper include/linking/formatting
# Adds VDS subdirectory and includes test scripts for repart, clear, and mkgrp if serial tests are enabled
# Supports both static and shared builds, and conditional formatting

cmake_minimum_required (VERSION 3.26)
project (HDF5_TOOLS_TEST_MISC C)

# --------------------------------------------------------------------
# Add the misc test executables
# --------------------------------------------------------------------
add_executable (h5clear_gentest ${HDF5_TOOLS_TEST_MISC_SOURCE_DIR}/h5clear_gentest.c)
target_include_directories (h5clear_gentest PRIVATE "${HDF5_SRC_INCLUDE_DIRS};${HDF5_TEST_SRC_DIR};${HDF5_SRC_BINARY_DIR};$<$<BOOL:${HDF5_ENABLE_PARALLEL}>:${MPI_C_INCLUDE_DIRS}>")
if (HDF5_BUILD_STATIC_TOOLS)
  TARGET_C_PROPERTIES (h5clear_gentest STATIC)
  target_link_libraries (h5clear_gentest PRIVATE ${HDF5_TOOLS_LIB_TARGET} ${HDF5_TEST_LIB_TARGET})
else ()
  TARGET_C_PROPERTIES (h5clear_gentest SHARED)
  target_link_libraries (h5clear_gentest PRIVATE ${HDF5_TOOLS_LIBSH_TARGET} ${HDF5_TEST_LIBSH_TARGET})
endif ()
set_target_properties (h5clear_gentest PROPERTIES FOLDER tools)
#add_test (NAME H5CLEAR-h5clear_gentest COMMAND $<TARGET_FILE:h5clear_gentest>)

#-----------------------------------------------------------------------------
# Add Target to clang-format
#-----------------------------------------------------------------------------
if (HDF5_ENABLE_FORMATTERS)
  clang_format (HDF5_TOOLS_TEST_MISC_h5clear_gentest_FORMAT h5clear_gentest)
endif ()

add_subdirectory (vds)


add_executable (h5repart_test ${HDF5_TOOLS_TEST_MISC_SOURCE_DIR}/repart_test.c)
target_include_directories (h5repart_test PRIVATE "${HDF5_SRC_INCLUDE_DIRS};${HDF5_SRC_BINARY_DIR};$<$<BOOL:${HDF5_ENABLE_PARALLEL}>:${MPI_C_INCLUDE_DIRS}>")
if (BUILD_STATIC_LIBS)
  TARGET_C_PROPERTIES (h5repart_test STATIC)
  target_link_libraries (h5repart_test PRIVATE ${HDF5_TOOLS_LIB_TARGET} ${HDF5_LIB_TARGET})
else ()
  TARGET_C_PROPERTIES (h5repart_test SHARED)
  target_link_libraries (h5repart_test PRIVATE ${HDF5_TOOLS_LIBSH_TARGET} ${HDF5_LIBSH_TARGET})
endif ()
set_target_properties (h5repart_test PROPERTIES FOLDER tools)

#-----------------------------------------------------------------------------
# Add Target to clang-format
#-----------------------------------------------------------------------------
if (HDF5_ENABLE_FORMATTERS)
  clang_format (HDF5_TOOLS_TEST_MISC_h5repart_test_FORMAT h5repart_test)
endif ()

add_executable (clear_open_chk ${HDF5_TOOLS_TEST_MISC_SOURCE_DIR}/clear_open_chk.c)
target_include_directories (clear_open_chk PRIVATE "${HDF5_SRC_INCLUDE_DIRS};${HDF5_SRC_BINARY_DIR};$<$<BOOL:${HDF5_ENABLE_PARALLEL}>:${MPI_C_INCLUDE_DIRS}>")
if (BUILD_STATIC_LIBS)
  TARGET_C_PROPERTIES (clear_open_chk STATIC)
  target_link_libraries (clear_open_chk PRIVATE ${HDF5_TOOLS_LIB_TARGET} ${HDF5_LIB_TARGET})
else ()
  TARGET_C_PROPERTIES (clear_open_chk SHARED)
  target_link_libraries (clear_open_chk PRIVATE ${HDF5_TOOLS_LIBSH_TARGET} ${HDF5_LIBSH_TARGET})
endif ()
set_target_properties (clear_open_chk PROPERTIES FOLDER tools)

#-----------------------------------------------------------------------------
# Add Target to clang-format
#-----------------------------------------------------------------------------
if (HDF5_ENABLE_FORMATTERS)
  clang_format (HDF5_TOOLS_TEST_MISC_clear_open_chk_FORMAT clear_open_chk)
endif ()

if (HDF5_TEST_SERIAL)
  # test for options of several tools that their own tests do not use
  if (NOT HDF5_ENABLE_USING_MEMCHECKER)
    add_test (
        NAME H5TOOLS-options
        COMMAND "${CMAKE_COMMAND}"
            -D "H5STAT=$<TARGET_FILE:h5stat>"
            -D "H5DIFF=$<TARGET_FILE:h5diff>"
            -D "H5MKGRP=$<TARGET_FILE:h5mkgrp>"
            -D "H5REPART=$<TARGET_FILE:h5repart>"
            -D "H5COPY=$<TARGET_FILE:h5copy>"
            -D "H5FORMAT_CONVERT=$<TARGET_FILE:h5format_convert>"
            -D "H5DUMP=$<TARGET_FILE:h5dump>"
            -D "H5JAM=$<TARGET_FILE:h5jam>"
            -D "H5UNJAM=$<TARGET_FILE:h5unjam>"
            -D "EMULATOR=${CMAKE_CROSSCOMPILING_EMULATOR}"
            -D "FILES_DIR=${HDF5_TOOLS_TST_DIR}/testfiles"
            -D "WORK_DIR=${PROJECT_BINARY_DIR}/tools_options"
            -P "${HDF5_TOOLS_TEST_MISC_SOURCE_DIR}/tools_options.cmake"
    )
    if ("H5TOOLS-options" MATCHES "${HDF5_DISABLE_TESTS_REGEX}")
      set_tests_properties (H5TOOLS-options PROPERTIES DISABLED true)
    endif ()
  endif ()

  include (CMakeTestsRepart.cmake)
  include (CMakeTestsClear.cmake)
  include (CMakeTestsMkgrp.cmake)
endif ()
