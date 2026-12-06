# Tests of the executables: outputs are compared with reference files.
set(DATA "${GRADES_ROOT}/test/data")
set(EXPECTED "${CMAKE_CURRENT_SOURCE_DIR}/expected")
set(RUNNER "${CMAKE_CURRENT_SOURCE_DIR}/run-app-test.cmake")
set(CONVERT_RUNNER "${CMAKE_CURRENT_SOURCE_DIR}/run-convert-test.cmake")
set(REFERENCE "${GRADES_ROOT}/test/tools/reference-average.py")

find_program(XMLLINT_EXECUTABLE xmllint)
find_package(Python3 COMPONENTS Interpreter QUIET)
if(NOT Python3_FOUND)
  find_program(PYTHON_EXECUTABLE NAMES python3 python)
  set(Python3_EXECUTABLE ${PYTHON_EXECUTABLE})
endif()

string(REPLACE ";" "|" VALGRIND_ARG "${VALGRIND_COMMAND}")

# app_test(NAME APP ARGS <args separated by |> [other variables of the runner])
function(app_test NAME APP ARGS)
  set(OPTIONS "")
  foreach(OPTION ${ARGN})
    list(APPEND OPTIONS "-D${OPTION}")
  endforeach()
  set(COMMAND_LINE
    -DAPP=$<TARGET_FILE:${APP}>
    "-DARGS=${ARGS}"
    -DWORKDIR=${CMAKE_CURRENT_BINARY_DIR}/work/${NAME}
    ${OPTIONS}
    -P ${RUNNER})
  add_test(NAME ${NAME} COMMAND ${CMAKE_COMMAND} ${COMMAND_LINE})
  if(USE_VALGRIND)
    add_test(NAME ${NAME}[valgrind] COMMAND ${CMAKE_COMMAND}
      "-DVALGRIND=${VALGRIND_ARG}" -DWORKDIR=${CMAKE_CURRENT_BINARY_DIR}/work/${NAME}-valgrind
      ${COMMAND_LINE})
  endif()
endfunction()

# ---------------------------------------------------------------- average
app_test(average-subject-example grades-average "${DATA}/valid/grades.csv|average.csv"
  "COMPARE=average.csv|${EXPECTED}/subject-average.csv")
app_test(average-to-stdout grades-average "${DATA}/valid/grades.csv|-"
  "EXPECT_STDOUT=${EXPECTED}/subject-average.csv")
app_test(average-from-stdin grades-average "-|-"
  "STDIN=${DATA}/valid/grades.csv" "EXPECT_STDOUT=${EXPECTED}/subject-average.csv")

file(GLOB VALID_FILES ${DATA}/valid/*.csv)
foreach(FILE ${VALID_FILES})
  get_filename_component(NAME ${FILE} NAME_WE)
  set(OPTIONS "COMPARE=out.csv|${EXPECTED}/average-${NAME}.csv")
  if(Python3_EXECUTABLE)
    # cross-check with an independent implementation written in Python
    list(APPEND OPTIONS "PYTHON=${Python3_EXECUTABLE}|${REFERENCE}|--check|${FILE}|out.csv")
  endif()
  app_test(average-${NAME} grades-average "${FILE}|out.csv" ${OPTIONS})
endforeach()

# the output may be the input file
file(COPY ${DATA}/valid/grades.csv DESTINATION ${CMAKE_CURRENT_BINARY_DIR}/in-place)
add_test(NAME average-in-place
  COMMAND ${CMAKE_COMMAND} -DAPP=$<TARGET_FILE:grades-average>
    "-DARGS=${DATA}/valid/grades.csv|in-place.csv" -DWORKDIR=${CMAKE_CURRENT_BINARY_DIR}/work/in-place
    "-DCOMPARE=in-place.csv|${EXPECTED}/subject-average.csv" -P ${RUNNER})

# errors: one test per invalid file, nothing is written
file(GLOB INVALID_FILES ${DATA}/invalid/*.csv)
foreach(FILE ${INVALID_FILES})
  get_filename_component(NAME ${FILE} NAME_WE)
  app_test(average-invalid-${NAME} grades-average "${FILE}|out.csv"
    EXPECT_FAILURE=1 "EXPECT_STATUS=1" "EXPECT_STDERR=invalid/${NAME}.csv: " NO_FILE=out.csv)
endforeach()
app_test(average-missing-file grades-average "${DATA}/does-not-exist.csv|out.csv"
  EXPECT_FAILURE=1 EXPECT_STATUS=1 "EXPECT_STDERR=cannot open .*does-not-exist.csv" NO_FILE=out.csv)
app_test(average-unreadable-file grades-average "${DATA}/valid|out.csv"
  EXPECT_FAILURE=1 EXPECT_STATUS=1 NO_FILE=out.csv)
app_test(average-unwritable-output grades-average "${DATA}/valid/grades.csv|/does-not-exist/out.csv"
  EXPECT_FAILURE=1 EXPECT_STATUS=1 "EXPECT_STDERR=cannot open .* for writing")
app_test(average-usage-no-argument grades-average ""
  EXPECT_FAILURE=1 EXPECT_STATUS=2 "EXPECT_STDERR=Usage:")
app_test(average-usage-one-argument grades-average "${DATA}/valid/grades.csv"
  EXPECT_FAILURE=1 EXPECT_STATUS=2 "EXPECT_STDERR=Usage:")
app_test(average-usage-three-arguments grades-average "a|b|c"
  EXPECT_FAILURE=1 EXPECT_STATUS=2 "EXPECT_STDERR=Usage:")

# ---------------------------------------------------------------- display
app_test(display-subject-student-1 grades-display "${DATA}/valid/grades.csv|21000001"
  "EXPECT_STDOUT=${EXPECTED}/display-1.txt")
app_test(display-subject-student-3 grades-display "${DATA}/valid/grades.csv|21000003"
  "EXPECT_STDOUT=${EXPECTED}/display-3.txt")
app_test(display-ties grades-display "${DATA}/valid/ties.csv|2"
  "EXPECT_STDOUT=${EXPECTED}/display-ties.txt")
app_test(display-absent grades-display "${DATA}/valid/absent-grades.csv|2"
  "EXPECT_STDOUT=${EXPECTED}/display-absent.txt")
app_test(display-below-smallest grades-display "${DATA}/valid/max-below-smallest.csv|21000002"
  "EXPECT_STDOUT=${EXPECTED}/display-below.txt")
app_test(display-decimals grades-display "${DATA}/valid/decimals.csv|1"
  "EXPECT_STDOUT=${EXPECTED}/display-decimals.txt")
app_test(display-unknown-student grades-display "${DATA}/valid/grades.csv|99999999"
  EXPECT_FAILURE=1 EXPECT_STATUS=1 "EXPECT_STDERR=student '99999999' not found")
app_test(display-invalid-file grades-display "${DATA}/invalid/grade-above-20.csv|21000001"
  EXPECT_FAILURE=1 EXPECT_STATUS=1 "EXPECT_STDERR=outside \\[0, 20\\]")
app_test(display-missing-file grades-display "${DATA}/missing.csv|1"
  EXPECT_FAILURE=1 EXPECT_STATUS=1 "EXPECT_STDERR=cannot open")
app_test(display-usage grades-display "${DATA}/valid/grades.csv"
  EXPECT_FAILURE=1 EXPECT_STATUS=2 "EXPECT_STDERR=Usage:")

# ---------------------------------------------------------------- convert
file(GLOB CONVERT_FILES ${DATA}/valid/grades.csv ${DATA}/valid/absent-grades.csv
  ${DATA}/valid/ties.csv ${DATA}/valid/decimals.csv ${DATA}/valid/optional-cells.csv
  ${DATA}/valid/many-columns.csv ${DATA}/valid/leading-zeros.csv
  ${DATA}/valid/one-grade.csv ${DATA}/valid/empty-students.csv)
foreach(FILE ${CONVERT_FILES})
  get_filename_component(NAME ${FILE} NAME_WE)
  add_test(NAME convert-round-trip-${NAME}
    COMMAND ${CMAKE_COMMAND} -DAPP=$<TARGET_FILE:grades-convert> -DINPUT=${FILE}
      -DWORKDIR=${CMAKE_CURRENT_BINARY_DIR}/work/convert-${NAME} -P ${CONVERT_RUNNER})
  if(USE_VALGRIND)
    add_test(NAME convert-round-trip-${NAME}[valgrind]
      COMMAND ${CMAKE_COMMAND} -DAPP=$<TARGET_FILE:grades-convert> -DINPUT=${FILE}
        "-DVALGRIND=${VALGRIND_ARG}"
        -DWORKDIR=${CMAKE_CURRENT_BINARY_DIR}/work/convert-${NAME}-valgrind -P ${CONVERT_RUNNER})
  endif()
endforeach()
# the averages are not stored: they are computed again from the binary file
app_test(convert-output-csv-has-no-average grades-convert "${EXPECTED}/subject-average.csv|plain.csv"
  "COMPARE=plain.csv|${DATA}/valid/grades.csv")
app_test(convert-invalid-csv grades-convert "${DATA}/invalid/grade-nan.csv|out.dat"
  EXPECT_FAILURE=1 EXPECT_STATUS=1 "EXPECT_STDERR=not a number" NO_FILE=out.dat)
app_test(convert-invalid-binary-file grades-convert "${EXPECTED}/not-a-binary-file.dat|out.csv"
  EXPECT_FAILURE=1 EXPECT_STATUS=1 "EXPECT_STDERR=invalid binary file" NO_FILE=out.csv)
app_test(convert-bad-extension grades-convert "${DATA}/valid/grades.csv|out.txt"
  EXPECT_FAILURE=1 EXPECT_STATUS=2 "EXPECT_STDERR=must be .csv or .dat" NO_FILE=out.txt)
app_test(convert-usage grades-convert "a"
  EXPECT_FAILURE=1 EXPECT_STATUS=2 "EXPECT_STDERR=Usage:")

# -------------------------------------------------------------- histogram
set(CHECK_XML)
if(XMLLINT_EXECUTABLE)
  set(CHECK_XML "XMLLINT=${XMLLINT_EXECUTABLE}" CHECK_XML=out.svg)
endif()
app_test(histogram-subject-example grades-histogram "${DATA}/valid/grades.csv|Exam|10|out.svg"
  "COMPARE=out.svg|${EXPECTED}/histogram-exam.svg" ${CHECK_XML})
app_test(histogram-four-classes grades-histogram "${DATA}/valid/grades.csv|Project|4|out.svg"
  "COMPARE=out.svg|${EXPECTED}/histogram-project.svg" ${CHECK_XML})
app_test(histogram-one-class grades-histogram "${DATA}/valid/grades.csv|Exam|1|out.svg"
  "COMPARE=out.svg|${EXPECTED}/histogram-one-class.svg" ${CHECK_XML})
app_test(histogram-superimposed grades-histogram "${DATA}/valid/grades.csv|Exam,Project|5|out.svg"
  "COMPARE=out.svg|${EXPECTED}/histogram-multi.svg" ${CHECK_XML})
app_test(histogram-all-columns grades-histogram "${DATA}/valid/grades.csv|*|4|out.svg"
  "COMPARE=out.svg|${EXPECTED}/histogram-all.svg" ${CHECK_XML})
app_test(histogram-to-stdout grades-histogram "${DATA}/valid/grades.csv|Exam|10|-"
  "EXPECT_STDOUT=${EXPECTED}/histogram-exam.svg")
app_test(histogram-many-classes grades-histogram "${DATA}/valid/many-columns.csv|G3|1000|out.svg"
  ${CHECK_XML})
app_test(histogram-unknown-column grades-histogram "${DATA}/valid/grades.csv|Nope|10|out.svg"
  EXPECT_FAILURE=1 EXPECT_STATUS=1 "EXPECT_STDERR=unknown column 'Nope'" NO_FILE=out.svg)
app_test(histogram-unknown-column-in-list grades-histogram "${DATA}/valid/grades.csv|Exam,Nope|10|out.svg"
  EXPECT_FAILURE=1 EXPECT_STATUS=1 "EXPECT_STDERR=unknown column 'Nope'" NO_FILE=out.svg)
app_test(histogram-invalid-file grades-histogram "${DATA}/invalid/grade-nan.csv|Exam|10|out.svg"
  EXPECT_FAILURE=1 EXPECT_STATUS=1 "EXPECT_STDERR=not a number" NO_FILE=out.svg)
foreach(CLASSES zero minus-3 abc 10x 1001 empty)
  set(VALUE ${CLASSES})
  if(CLASSES STREQUAL "zero")
    set(VALUE 0)
  elseif(CLASSES STREQUAL "minus-3")
    set(VALUE -3)
  elseif(CLASSES STREQUAL "empty")
    set(VALUE "")
  endif()
  app_test(histogram-bad-classes-${CLASSES} grades-histogram "${DATA}/valid/grades.csv|Exam|${VALUE}|out.svg"
    EXPECT_FAILURE=1 EXPECT_STATUS=2 "EXPECT_STDERR=Usage:" NO_FILE=out.svg)
endforeach()
app_test(histogram-usage grades-histogram "${DATA}/valid/grades.csv|Exam"
  EXPECT_FAILURE=1 EXPECT_STATUS=2 "EXPECT_STDERR=Usage:")

# ------------------------------------------------- random cohorts (Python)
if(Python3_EXECUTABLE)
  add_test(NAME average-random-cohorts
    COMMAND ${Python3_EXECUTABLE} ${GRADES_ROOT}/test/tools/random-cohorts.py
      $<TARGET_FILE:grades-average> ${REFERENCE} ${CMAKE_CURRENT_BINARY_DIR}/work/random)
endif()
