# Runs one application and checks its behaviour.
#
# Variables (given with -D on the command line):
#   APP              the program to run
#   ARGS             its arguments separated by "|" (paths are relative to WORKDIR)
#   WORKDIR          the directory where it runs (created, emptied)
#   VALGRIND         the valgrind command, words separated by "|" (optional)
#   EXPECT_FAILURE   if set, the program must fail (status 1 or 2) and write on stderr
#   EXPECT_STATUS    the exact status expected (optional)
#   EXPECT_STDERR    regular expression that stderr must match (optional)
#   EXPECT_STDOUT    file that stdout must reproduce exactly (optional)
#   COMPARE          "produced|expected": the produced file must equal the expected one
#   NO_FILE          file that must not exist after the run (optional)
#   XMLLINT          "xmllint|path" then the produced file named by CHECK_XML must be valid XML
#   CHECK_XML        produced file to check with xmllint (optional)
#   PYTHON           "python|script|input|output": cross-check of the averages (optional)
#   STDIN            file given on the standard input (optional)

file(REMOVE_RECURSE "${WORKDIR}")
file(MAKE_DIRECTORY "${WORKDIR}")

string(REPLACE "|" ";" ARGS_LIST "${ARGS}")
string(REPLACE "|" ";" VALGRIND_LIST "${VALGRIND}")

set(INPUT_OPTION)
if(STDIN)
  set(INPUT_OPTION INPUT_FILE "${STDIN}")
endif()

execute_process(
  COMMAND ${VALGRIND_LIST} "${APP}" ${ARGS_LIST}
  WORKING_DIRECTORY "${WORKDIR}"
  RESULT_VARIABLE status
  OUTPUT_VARIABLE out
  ERROR_VARIABLE err
  ${INPUT_OPTION}
)

if(status EQUAL 125)
  message(FATAL_ERROR "valgrind reported an error:\n${err}")
endif()

if(EXPECT_FAILURE)
  if(status EQUAL 0)
    message(FATAL_ERROR "the program should have failed")
  endif()
  if(err STREQUAL "")
    message(FATAL_ERROR "the program failed without any message on stderr")
  endif()
endif()
if(NOT "${EXPECT_STATUS}" STREQUAL "" AND NOT status EQUAL EXPECT_STATUS)
  message(FATAL_ERROR "status ${status} instead of ${EXPECT_STATUS}\n${err}")
endif()
if(NOT EXPECT_FAILURE AND "${EXPECT_STATUS}" STREQUAL "" AND NOT status EQUAL 0)
  message(FATAL_ERROR "the program failed (status ${status}):\n${err}")
endif()
if(EXPECT_STDERR AND NOT err MATCHES "${EXPECT_STDERR}")
  message(FATAL_ERROR "stderr does not match '${EXPECT_STDERR}':\n${err}")
endif()
if(NOT EXPECT_FAILURE AND NOT err STREQUAL "")
  message(FATAL_ERROR "unexpected output on stderr:\n${err}")
endif()
if(EXPECT_STDOUT)
  file(READ "${EXPECT_STDOUT}" expected_out)
  if(NOT out STREQUAL expected_out)
    message(FATAL_ERROR "stdout differs from ${EXPECT_STDOUT}:\n${out}")
  endif()
endif()
if(COMPARE)
  string(REPLACE "|" ";" PAIR "${COMPARE}")
  list(GET PAIR 0 produced)
  list(GET PAIR 1 expected)
  if(NOT EXISTS "${WORKDIR}/${produced}")
    message(FATAL_ERROR "${produced} has not been produced")
  endif()
  execute_process(
    COMMAND ${CMAKE_COMMAND} -E compare_files "${WORKDIR}/${produced}" "${expected}"
    RESULT_VARIABLE different
  )
  if(different)
    file(READ "${WORKDIR}/${produced}" content)
    message(FATAL_ERROR "${produced} differs from ${expected}:\n${content}")
  endif()
endif()
if(NO_FILE AND EXISTS "${WORKDIR}/${NO_FILE}")
  message(FATAL_ERROR "${NO_FILE} must not be created")
endif()
if(XMLLINT AND CHECK_XML)
  string(REPLACE "|" ";" XMLLINT_LIST "${XMLLINT}")
  execute_process(COMMAND ${XMLLINT_LIST} --noout "${WORKDIR}/${CHECK_XML}"
                  RESULT_VARIABLE invalid ERROR_VARIABLE xml_err)
  if(invalid)
    message(FATAL_ERROR "${CHECK_XML} is not valid XML:\n${xml_err}")
  endif()
endif()
if(PYTHON)
  string(REPLACE "|" ";" PYTHON_LIST "${PYTHON}")
  execute_process(COMMAND ${PYTHON_LIST} RESULT_VARIABLE mismatch
                  OUTPUT_VARIABLE py_out ERROR_VARIABLE py_err
                  WORKING_DIRECTORY "${WORKDIR}")
  if(mismatch)
    message(FATAL_ERROR "the averages differ from the reference implementation:\n${py_out}${py_err}")
  endif()
endif()
