find_program(CCLINT_EXECUTABLE NAMES cclint)
mark_as_advanced(CCLINT_EXECUTABLE)

function(enable_cclint)
  if(CCLINT_EXECUTABLE)
    file(GLOB_RECURSE LINT_FILES
      "${GRADES_ROOT}/src/grades/*.c"
      "${GRADES_ROOT}/src/grades/*.h"
      "${GRADES_ROOT}/test/grades/*.c"
    )
    add_custom_target(cclint
      COMMAND
        ${CCLINT_EXECUTABLE}
          --repository="${GRADES_ROOT}/src/"
          ${LINT_FILES}
      WORKING_DIRECTORY "${GRADES_ROOT}"
      COMMENT "Check style using cclint."
    )
  endif(CCLINT_EXECUTABLE)
endfunction(enable_cclint)
