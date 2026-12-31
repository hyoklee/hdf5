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
# Runs h5watch on a dataset while extend_dset changes the dimensions of that
# dataset, then stops h5watch with SIGTERM. It follows TEST_WATCH() of
# testh5watch.sh.in. The output depends on when h5watch polls the dataset, so
# it is not compared with a reference: extend_dset must succeed and h5watch
# must report that it monitors the dataset.
#
#   TEST_SHELL    - a POSIX shell
#   TEST_WATCH    - h5watch
#   TEST_EXTEND   - extend_dset
#   TEST_FILE     - the file from h5watchgentest
#   TEST_FOLDER   - a directory that this run has for itself
#   TEST_DSET     - the name of the dataset
#   TEST_ACTION1  - change of the first dimension
#   TEST_ACTION2  - change of the second dimension
#   TEST_OPTIONS  - options for h5watch, as a list

foreach (required TEST_SHELL TEST_WATCH TEST_EXTEND TEST_FILE TEST_FOLDER TEST_DSET TEST_ACTION1 TEST_ACTION2)
  if (NOT DEFINED ${required})
    message (FATAL_ERROR "${required} is not defined")
  endif ()
endforeach ()

file (REMOVE_RECURSE "${TEST_FOLDER}")
file (MAKE_DIRECTORY "${TEST_FOLDER}")
file (COPY "${TEST_FILE}" DESTINATION "${TEST_FOLDER}")
get_filename_component (test_file_name "${TEST_FILE}" NAME)

# extend_dset writes the file writer_message when it has opened the dataset,
# and then waits for the file reader_message before it changes the dataset
file (WRITE "${TEST_FOLDER}/run.sh" [=[
"$EXTEND" "$FILE" "$DSET" "$ACTION1" "$ACTION2" &
extend_pid=$!
tries=0
while [ ! -e writer_message ] && [ $tries -lt 60 ]; do
    sleep 1
    tries=`expr $tries + 1`
done
if [ ! -e writer_message ]; then
    echo "extend_dset did not start"
    kill $extend_pid
    exit 1
fi
rm -f writer_message
"$WATCH" "$@" "$FILE/$DSET" > watch.out 2>&1 &
watch_pid=$!
: > reader_message
wait $extend_pid
extend_exit=$?
sleep 2
kill $watch_pid
wait $watch_pid
exit $extend_exit
]=])

set (ENV{EXTEND} "${TEST_EXTEND}")
set (ENV{WATCH} "${TEST_WATCH}")
set (ENV{FILE} "${test_file_name}")
set (ENV{DSET} "${TEST_DSET}")
set (ENV{ACTION1} "${TEST_ACTION1}")
set (ENV{ACTION2} "${TEST_ACTION2}")

execute_process (
    COMMAND "${TEST_SHELL}" run.sh ${TEST_OPTIONS}
    WORKING_DIRECTORY "${TEST_FOLDER}"
    RESULT_VARIABLE test_result
    OUTPUT_VARIABLE test_output
    ERROR_VARIABLE test_output
)

set (watch_output "")
if (EXISTS "${TEST_FOLDER}/watch.out")
  file (READ "${TEST_FOLDER}/watch.out" watch_output)
endif ()
message (STATUS "h5watch output:\n${watch_output}")

if (NOT test_result EQUAL "0")
  message (FATAL_ERROR "extend_dset failed with ${test_result}: ${test_output}")
endif ()
if (NOT watch_output MATCHES "Monitoring dataset")
  message (FATAL_ERROR "h5watch did not monitor ${TEST_DSET}")
endif ()

file (REMOVE_RECURSE "${TEST_FOLDER}")
