# Convenience entry point: `cmake ..` from a build directory at the root of the
# project does the same as `cmake ../src`.
cmake_minimum_required(VERSION 3.5...3.30)
include(${CMAKE_CURRENT_SOURCE_DIR}/src/CMakeLists.txt)
