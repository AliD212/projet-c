set(CMAKE_INSTALL_RPATH_USE_LINK_PATH true)
set(CMAKE_INSTALL_RPATH "${CMAKE_INSTALL_PREFIX}/lib")

include_directories(${GRADES_SRC})

set(GRADES_SOURCES
  grades.c
  text-buffer.c
  scale.c
  student.c
  cohort.c
  histogram.c
  csv.c
  svg.c
)
set(GRADES_APP_SOURCES app-utils.c app-utils.h)
set(GRADES_HEADERS
  grades.h
  text-buffer.h
  scale.h
  student.h
  cohort.h
  histogram.h
  csv.h
  svg.h
)
# Private files, never installed.
set(GRADES_PRIVATE
  trace.inc
  text-buffer.inc
  scale.inc
  student.inc
  cohort.inc
  histogram.inc
)

add_library(grades SHARED ${GRADES_SOURCES} ${GRADES_HEADERS} ${GRADES_PRIVATE})
add_library(gradesStatic STATIC ${GRADES_SOURCES} ${GRADES_HEADERS} ${GRADES_PRIVATE})
set_target_properties(gradesStatic PROPERTIES OUTPUT_NAME grades)
set_target_properties(grades PROPERTIES VERSION ${PROJECT_VERSION} SOVERSION ${PROJECT_VERSION_MAJOR})

find_library(MATH_LIBRARY m)
if(MATH_LIBRARY)
  target_link_libraries(grades ${MATH_LIBRARY})
  target_link_libraries(gradesStatic ${MATH_LIBRARY})
endif()

if(GRADES_TRACE)
  target_compile_definitions(grades PUBLIC GRADES_TRACE_ENABLED)
  target_compile_definitions(gradesStatic PUBLIC GRADES_TRACE_ENABLED)
endif()

set(GRADES_APPS grades-average grades-display grades-convert grades-histogram)
foreach(APP ${GRADES_APPS})
  add_executable(${APP} ${APP}.c ${GRADES_APP_SOURCES})
  add_dependencies(${APP} grades)
  target_link_libraries(${APP} grades)
endforeach(APP ${GRADES_APPS})

configure_file(
  ${CMAKE_CURRENT_SOURCE_DIR}/grades.pc.in
  ${CMAKE_CURRENT_BINARY_DIR}/grades.pc
  @ONLY
)
install(
  FILES ${CMAKE_CURRENT_BINARY_DIR}/grades.pc
  DESTINATION share/pkgconfig
  COMPONENT "PkgConfig"
)

include(CMakePackageConfigHelpers)
configure_package_config_file(
  ${CMAKE_CURRENT_SOURCE_DIR}/GradesConfig.cmake.in
  ${CMAKE_CURRENT_BINARY_DIR}/GradesConfig.cmake
  INSTALL_DESTINATION cmake
)
install(
  FILES ${CMAKE_CURRENT_BINARY_DIR}/GradesConfig.cmake
  DESTINATION cmake
)

install(
  TARGETS grades gradesStatic ${GRADES_APPS}
  LIBRARY DESTINATION lib COMPONENT "Library"
  ARCHIVE DESTINATION lib COMPONENT "Library"
  RUNTIME DESTINATION bin COMPONENT "Runtime"
)

install(
  FILES ${GRADES_HEADERS}
  DESTINATION include/grades
  COMPONENT "Header"
)

find_package(Coverage)
enable_coverage()

find_package(HtmlCoverage)
enable_html_coverage()
