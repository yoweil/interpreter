include(FetchContent)

FetchContent_Declare(
  googletest
  GIT_REPOSITORY https://github.com/google/googletest.git
  GIT_TAG release-1.12.1
)

set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

enable_testing()

add_executable(
  itmoscript_tests
  function_test.cpp
  types_test.cpp
  loop_and_branch_test.cpp
  slices_and_flow_test.cpp
  list_and_string_ops_test.cpp
  string_list_stdlib_test.cpp
  math_stdlib_test.cpp
  lexer_tests.cpp
  ../src/lexer/lexer.cpp
  ../src/parser/parser.cpp
  parser_tests.cpp
  ast_tests.cpp
  methods_test.cpp
  system_stdlib_test.cpp
)

target_link_libraries(
  itmoscript_tests
  itmoscript
  GTest::gtest_main
)

target_include_directories(itmoscript_tests PUBLIC ${PROJECT_SOURCE_DIR})

include(GoogleTest)

gtest_discover_tests(itmoscript_tests)