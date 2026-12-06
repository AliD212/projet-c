cmake_minimum_required(VERSION 3.5...3.30)

project(Grades C)

if(POLICY CMP0110) # cmake version >= 3.19
  cmake_policy(SET CMP0110 NEW)
endif()

set(PROJECT_VERSION_MAJOR 1)
set(PROJECT_VERSION_MINOR 0)
set(PROJECT_VERSION_PATCH 0)
set(PROJECT_VERSION ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}.${PROJECT_VERSION_PATCH})
set(VERSION ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR})

# Directory of this file and root of the project: this file is the entry point
# of the build (cmake ../src), the tests and the docs live next to src/.
get_filename_component(GRADES_SRC "${CMAKE_CURRENT_LIST_DIR}" ABSOLUTE)
get_filename_component(GRADES_ROOT "${GRADES_SRC}/.." ABSOLUTE)

set(CMAKE_MODULE_PATH "${GRADES_ROOT}/cmake")

# Install in ~/.local by default so that `make install` needs no privilege.
if(CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT AND DEFINED ENV{HOME})
  set(CMAKE_INSTALL_PREFIX "$ENV{HOME}/.local" CACHE PATH "Install path prefix" FORCE)
endif()

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

option(GRADES_TRACE "Print traces on stderr from the library" OFF)
option(GRADES_WERROR "Treat compiler warnings as errors" OFF)

if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
  if(GRADES_WERROR)
    add_compile_options(-Werror)
  endif()
endif()

enable_testing()

find_package(Valgrind)

find_package(CppCheck)
enable_cppcheck()

find_package(CcLint)
enable_cclint()

find_package(ClangFormat)
enable_clang_format()

find_package(FlawFinder)
enable_flaw_finder()

add_subdirectory(${GRADES_SRC}/grades ${CMAKE_BINARY_DIR}/grades)
add_subdirectory(${GRADES_ROOT}/test ${CMAKE_BINARY_DIR}/test)
add_subdirectory(${GRADES_ROOT}/docs ${CMAKE_BINARY_DIR}/docs)

set(CPACK_PACKAGE_NAME "c-grades")
set(CPACK_PACKAGE_VERSION ${PROJECT_VERSION})
set(CPACK_GENERATOR "ZIP")
set(CPACK_SOURCE_GENERATOR "ZIP")
set(CPACK_SOURCE_IGNORE_FILES "/\\\\..*;~$;/build/;${CPACK_SOURCE_IGNORE_FILES}")
include(CPack)
