# Round trips of grades-convert: CSV -> binary -> CSV must give back the CSV
# (the files used are written in the canonical form).
#
# Variables: APP, INPUT (a CSV file), WORKDIR, VALGRIND (optional, "|" separated)

file(REMOVE_RECURSE "${WORKDIR}")
file(MAKE_DIRECTORY "${WORKDIR}")
string(REPLACE "|" ";" VALGRIND_LIST "${VALGRIND}")

function(run)
  execute_process(COMMAND ${VALGRIND_LIST} "${APP}" ${ARGN}
                  WORKING_DIRECTORY "${WORKDIR}"
                  RESULT_VARIABLE status ERROR_VARIABLE err)
  if(NOT status EQUAL 0)
    message(FATAL_ERROR "grades-convert ${ARGN} failed (${status}):\n${err}")
  endif()
endfunction()

run("${INPUT}" back.dat)
run(back.dat back.csv)
execute_process(COMMAND ${CMAKE_COMMAND} -E compare_files back.csv "${INPUT}"
                WORKING_DIRECTORY "${WORKDIR}" RESULT_VARIABLE different)
if(different)
  message(FATAL_ERROR "csv -> dat -> csv does not give back ${INPUT}")
endif()
# The binary file is not the CSV file: it is smaller or at least different.
execute_process(COMMAND ${CMAKE_COMMAND} -E compare_files back.dat "${INPUT}"
                WORKING_DIRECTORY "${WORKDIR}" RESULT_VARIABLE same_bytes)
if(NOT same_bytes)
  message(FATAL_ERROR "the binary file is identical to the CSV file")
endif()
# binary -> binary keeps the same data, hence the same bytes
run(back.dat again.dat)
execute_process(COMMAND ${CMAKE_COMMAND} -E compare_files back.dat again.dat
                WORKING_DIRECTORY "${WORKDIR}" RESULT_VARIABLE different)
if(different)
  message(FATAL_ERROR "dat -> dat changes the data")
endif()
# csv -> csv normalises the file
run("${INPUT}" again.csv)
execute_process(COMMAND ${CMAKE_COMMAND} -E compare_files again.csv "${INPUT}"
                WORKING_DIRECTORY "${WORKDIR}" RESULT_VARIABLE different)
if(different)
  message(FATAL_ERROR "csv -> csv changes the data")
endif()
