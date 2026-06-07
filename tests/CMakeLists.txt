# tests/CMakeLists.txt

add_executable(test_lexer
    test_lexer.cpp
    ../src/common/Error.cpp
    ../src/lexer/Token.cpp
    ../src/lexer/Lexer.cpp
)
target_include_directories(test_lexer PRIVATE ../include)
add_test(NAME lexer_unit_tests COMMAND test_lexer)
