cmake_minimum_required (VERSION 3.10)

project(dwarf_parser_unitest)

file(GLOB_RECURSE test_SRCS "*.cc")
file(GLOB_RECURSE dwarfParser_SRCS "../../src/dwarfParser.cc") 

add_executable(dwarf_parser_unitest main.cc ${test_SRCS} ${dwarfParser_SRCS})
target_link_libraries(dwarf_parser_unitest
  ${CONAN_LIBS_GTEST} ${CONAN_LIBS_JSONCPP} syms_idl)

install(TARGETS dwarf_parser_unitest
        DESTINATION ${PROJECT_BINARY_DIR}
        )