find_program(COVERAGE_EXECUTABLE lcov)
mark_as_advanced(COVERAGE_EXECUTABLE)
include(CMakeDependentOption)
cmake_dependent_option(BUILD_COVERAGE "Enabling coverage support" OFF "COVERAGE_EXECUTABLE" OFF)
mark_as_advanced(BUILD_COVERAGE)

if(BUILD_COVERAGE)
  set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} --coverage")
  set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} --coverage")
  set(CMAKE_SHARED_LINKER_FLAGS "${CMAKE_SHARED_LINKER_FLAGS} --coverage")
endif()

function(enable_coverage)
  if(BUILD_COVERAGE)
    add_custom_target(coverage
      ${COVERAGE_EXECUTABLE}
        --base-directory ${GRADES_ROOT}
        --directory ${CMAKE_BINARY_DIR}
        --capture
        --ignore-errors mismatch,inconsistent,negative,gcov,unused
        --output-file ${CMAKE_BINARY_DIR}/coverage.info
        --quiet
      COMMENT "Building coverage info"
      VERBATIM
    )
    set_directory_properties(PROPERTIES
      ADDITIONAL_CLEAN_FILES "${CMAKE_BINARY_DIR}/coverage.info"
    )
  endif()
endfunction(enable_coverage)
