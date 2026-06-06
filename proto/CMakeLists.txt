file(GLOB SYMS_PROTO_FILES "${CMAKE_SOURCE_DIR}/proto/*.proto")

set(PROTO_OUT_PATH "${SYMS_IDL_DIR}/shared")

file(MAKE_DIRECTORY "${PROTO_OUT_PATH}")

find_package(Protobuf REQUIRED)

add_library(syms_idl ${SYMS_PROTO_FILES})

set_target_properties(syms_idl PROPERTIES VERSION ${DWARF_PARSER_RELEASE_VERSION} SOVERSION ${DWARF_PARSER_VERSION_MAJOR})
target_link_libraries(syms_idl
    ${CONAN_LIBS}
)

# set(PROTO_SOURCE_DIR "${PROJECT_SOURCE_DIR}/proto_include/shared")
target_include_directories(syms_idl PUBLIC ${CMAKE_CURRENT_BINARY_DIR})
protobuf_generate(TARGET syms_idl LANGUAGE cpp PROTOC_OUT_DIR "${PROTO_OUT_PATH}" DESCRIPTOR_SET_OUT "${PROTO_OUT_PATH}")

install(DIRECTORY ${PROTO_OUT_PATH}/
        DESTINATION include/syms_idl/
        FILES_MATCHING PATTERN "*.h"
)

install(
  TARGETS syms_idl
  DESTINATION lib
)