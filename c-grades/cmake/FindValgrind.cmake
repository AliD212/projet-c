find_program(VALGRIND_EXECUTABLE valgrind)
mark_as_advanced(VALGRIND_EXECUTABLE)
include(CMakeDependentOption)
# Valgrind is used by default when it is installed (-DUSE_VALGRIND=OFF to disable).
cmake_dependent_option(USE_VALGRIND "Running tests using valgrind" ON "VALGRIND_EXECUTABLE" OFF)
mark_as_advanced(USE_VALGRIND)

# Command prefix to run a program under valgrind (empty if disabled).
set(VALGRIND_COMMAND "")
if(USE_VALGRIND)
  set(VALGRIND_COMMAND ${VALGRIND_EXECUTABLE} --leak-check=full --show-leak-kinds=definite,indirect,possible --errors-for-leak-kinds=definite,indirect,possible --quiet --error-exitcode=125)
endif()

# Adds the test NAME running the executable target TARGET and, with valgrind,
# the test NAME[valgrind].
function(valgrind_test NAME TARGET)
  add_test(NAME ${NAME} COMMAND $<TARGET_FILE:${TARGET}>)
  if(USE_VALGRIND)
    add_test(NAME ${NAME}[valgrind]
      COMMAND ${VALGRIND_COMMAND} $<TARGET_FILE:${TARGET}>)
  endif()
endfunction()
