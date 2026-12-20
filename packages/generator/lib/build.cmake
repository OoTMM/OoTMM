cmake_minimum_required(VERSION 3.10)

set(build_lock "${CMAKE_CURRENT_LIST_DIR}/../build/generator.lock")
file(LOCK "${build_lock}" TIMEOUT 0 RESULT_VARIABLE lock_result)
if(NOT lock_result STREQUAL "0")
  message(STATUS "Waiting for the other generator build to finish")
  file(LOCK "${build_lock}")
endif()

execute_process(COMMAND tsx ./lib/build.ts RESULT_VARIABLE result)
if(NOT result STREQUAL "0")
  message(FATAL_ERROR "Generator build failed with result ${result}")
endif()
