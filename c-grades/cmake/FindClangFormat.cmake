find_program(CLANG_FORMAT_EXECUTABLE NAMES clang-format)
mark_as_advanced(CLANG_FORMAT_EXECUTABLE)

function(enable_clang_format)
  if(CLANG_FORMAT_EXECUTABLE)
    file(GLOB_RECURSE FORMAT_FILES
      "${GRADES_ROOT}/src/grades/*.c"
      "${GRADES_ROOT}/src/grades/*.h"
      "${GRADES_ROOT}/src/grades/*.inc"
      "${GRADES_ROOT}/test/grades/*.c"
      "${GRADES_ROOT}/test/grades/*.inc"
    )
    add_custom_target(clang-format
      COMMAND
        ${CLANG_FORMAT_EXECUTABLE} -i -style=file ${FORMAT_FILES}
      COMMENT "Format sources."
    )
  endif(CLANG_FORMAT_EXECUTABLE)
endfunction(enable_clang_format)
