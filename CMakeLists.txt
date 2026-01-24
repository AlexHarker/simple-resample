cmake_minimum_required(VERSION 3.23 FATAL_ERROR)
project(simple-resample)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_VISIBILITY_PRESET hidden)
set(CMAKE_INTERPROCEDURAL_OPTIMIZATION TRUE)

set(MAX_SDK_BASE_DIR "${CMAKE_CURRENT_LIST_DIR}/dependencies/max-sdk-base" CACHE PATH "Location of the max-sdk-base repository")

include(${CMAKE_CURRENT_LIST_DIR}/cmake/platform-support/platform-support.cmake)
include("${MAX_SDK_BASE_DIR}/script/max-pretarget.cmake")

set_platform_overrides()
set_platform_output()

IF (WIN32)
  add_definitions(-DNOMINMAX)
ENDIF()

IF (CMAKE_CXX_COMPILER_ID STREQUAL "Clang" OR CMAKE_CXX_COMPILER_ID STREQUAL "AppleClang")
  # Flags for Clang
  set(CMAKE_CXX_FLAGS "-Wall -Wextra -Wno-unused-parameter -Wno-unused-function -Wno-ignored-attributes -Wno-strict-aliasing -Wno-invalid-offsetof -Wno-deprecated-declarations -Werror")
ELSEIF (CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
  # Flags for GCC
  set(CMAKE_CXX_FLAGS "-Wall -Wextra -Wno-unused-parameter -Wno-unused-function -Wno-ignored-attributes -Wno-strict-aliasing -Wno-cast-function-type -Wno-class-memaccess -Wno-invalid-offsetof -Wno-deprecated-declarations -Werror")
ELSEIF (CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
  # Flags for Visual Studio C++
ENDIF()

set(OBJECT_SOURCE ${CMAKE_CURRENT_LIST_DIR})
set(INCLUDE_BASE ${CMAKE_CURRENT_LIST_DIR}/dependencies/base)

include_directories( 
  "${MAX_SDK_BASE_DIR}/c74support/max-includes"
  "${MAX_SDK_BASE_DIR}/c74support/msp-includes"
  "${INCLUDE_BASE}"
)

include("${MAX_SDK_BASE_DIR}/script/max-pretarget.cmake")
set_platform_overrides()

include_directories("${MAX_SDK_INCLUDES}" "${MAX_SDK_MSP_INCLUDES}" "${INCLUDE_BASE}")

add_library(simple-resample MODULE "${CMAKE_CURRENT_LIST_DIR}/simple-resample~.cpp")

include("${MAX_SDK_BASE_DIR}/script/max-posttarget.cmake")
