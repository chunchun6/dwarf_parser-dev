cmake_minimum_required(VERSION 3.12)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
project(dwarf_parser)

include(${CMAKE_BINARY_DIR}/conanbuildinfo.cmake)
conan_basic_setup()

set(DWARF_PARSER_RELEASE_VERSION ${DWARF_PARSER_VERSION_MAJOR}.${DWARF_PARSER_VERSION_MINOR}.${DWARF_PARSER_VERSION_PATCH})
if(NOT DEFINED DWARF_PARSER_VERSION_PRERELEASE)
    set(DWARF_PARSER_VERSION ${DWARF_PARSER_RELEASE_VERSION})
else()
    set(DWARF_PARSER_VERSION ${DWARF_PARSER_RELEASE_VERSION}-${DWARF_PARSER_VERSION_PRERELEASE})
endif()
if(DEFINED DWARF_PARSER_VERSION_BUILD)
    set(DWARF_PARSER_VERSION ${DWARF_PARSER_VERSION}+${DWARF_PARSER_VERSION_BUILD})
endif()

find_package(Git QUIET)
if(GIT_FOUND)

#获取最近一次commit的hash值
set(DWARF_PARSER_LATEST_COMMIT_HASH "")
execute_process(
    COMMAND ${GIT_EXECUTABLE} log -1 --pretty=format:%H
    OUTPUT_VARIABLE DWARF_PARSER_LATEST_COMMIT_HASH
    OUTPUT_STRIP_TRAILING_WHITESPACE
    ERROR_QUIET
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
)

#git 分支名称
set(DWARF_PARSER_BRANCH_NAME "")
execute_process(
    COMMAND ${GIT_EXECUTABLE} symbolic-ref --short -q HEAD
    OUTPUT_VARIABLE DWARF_PARSER_BRANCH_NAME
    OUTPUT_STRIP_TRAILING_WHITESPACE
    ERROR_QUIET
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
)
endif()

#编译时间
set(DWARF_PARSER_COMPILE_TIME "")
execute_process(
    COMMAND date
    OUTPUT_VARIABLE DWARF_PARSER_COMPILE_TIME
    OUTPUT_STRIP_TRAILING_WHITESPACE
    ERROR_QUIET
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
)

#编译用户名
set(DWARF_PARSER_BUILD_USERNAME "")
execute_process(
    COMMAND whoami
    OUTPUT_VARIABLE DWARF_PARSER_BUILD_USERNAME
    OUTPUT_STRIP_TRAILING_WHITESPACE
    ERROR_QUIET
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
)

configure_file (
  ${PROJECT_SOURCE_DIR}/dwarf_parser_version.h.ini
  ${PROJECT_BINARY_DIR}/dwarf_parser_version.h
)

# set and add some build flag
set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} ${MASK_DDS_COMPILE_WARNING_FLAGS}")
if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -Wpedantic")
endif()
include_directories(include)
include(cmake/DWARF_PARSERCompileOptions.cmake)

# define some variant
set(MAIN_EXEC_NAME dwarf_parser)
set(SYMS_IDL_DIR ${CMAKE_BINARY_DIR})
set(DWARF_PARSER_DIR ${CMAKE_CURRENT_SOURCE_DIR})
include_directories(${SYMS_IDL_DIR})

# add unitest and demo
add_subdirectory(doc)
add_subdirectory(proto)
add_subdirectory(src)
add_subdirectory(test)
#add_subdirectory(test/demo)

add_custom_target(copy_compile_commands
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CMAKE_BINARY_DIR}/compile_commands.json
        ${CMAKE_SOURCE_DIR}/compile_commands.json
    COMMENT "Copying compile_commands.json to source directory"
)

add_dependencies(${MAIN_EXEC_NAME} copy_compile_commands)
