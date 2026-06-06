file(GLOB ${MAIN_EXEC_NAME}_SRCS "./*.cc")

add_executable(${MAIN_EXEC_NAME}
  ${${MAIN_EXEC_NAME}_SRCS}
)

target_link_libraries(${MAIN_EXEC_NAME}
  ${CONAN_LIBS}
  syms_idl
)

install(
  TARGETS ${MAIN_EXEC_NAME}
  DESTINATION bin
)

# install(
#   DIRECTORY ${PROJECT_SOURCE_DIR}/include/
#   DESTINATION include
# )
