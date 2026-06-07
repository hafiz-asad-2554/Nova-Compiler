/// @file test_lexer.cpp
/// @brief Simple unit test suite for the handwritten Lexer.

#include "lexer/Lexer.h"
#include <iostream>
#include <cassert>

void testBasicTokens() {
    std::string source = "int main() { return 0; }";
    compiler::Lexer lexer(source, "test.cpp");
    std::vector<compiler::Token> tokens = lexer.tokenize();

    assert(tokens.size() > 0);
    assert(tokens[0].kind == compiler::TokenKind::Kw_int);
    assert(tokens[1].kind == compiler::TokenKind::Identifier);
    assert(tokens[1].lexeme == "main");
    assert(tokens[2].kind == compiler::TokenKind::LeftParen);
    assert(tokens[3].kind == compiler::TokenKind::RightParen);
    assert(tokens[4].kind == compiler::TokenKind::LeftBrace);
    assert(tokens[5].kind == compiler::TokenKind::Kw_return);
    assert(tokens[6].kind == compiler::TokenKind::IntLiteral);
    assert(tokens[6].intValue == 0);
    assert(tokens[7].kind == compiler::TokenKind::Semicolon);
    assert(tokens[8].kind == compiler::TokenKind::RightBrace);
    assert(tokens[9].kind == compiler::TokenKind::Eof);

    std::cout << "[Test Passed] testBasicTokens\n";
}

void testLiteralsAndOperators() {
    std::string source = "double value = 3.14159; bool flag = true; float x = 2.5f; char c = '\\n';";
    compiler::Lexer lexer(source, "test.cpp");
    std::vector<compiler::Token> tokens = lexer.tokenize();

    // 0: double, 1: value, 2: =, 3: 3.14159, 4: ;
    assert(tokens[0].kind == compiler::TokenKind::Kw_double);
    assert(tokens[3].kind == compiler::TokenKind::FloatLiteral);
    assert(tokens[3].floatValue == 3.14159);

    // 5: bool, 6: flag, 7: =, 8: true, 9: ;
    assert(tokens[5].kind == compiler::TokenKind::Kw_bool);
    assert(tokens[8].kind == compiler::TokenKind::BoolLiteral);
    assert(tokens[8].intValue == 1);

    // 10: float, 11: x, 12: =, 13: 2.5, 14: ;
    assert(tokens[10].kind == compiler::TokenKind::Kw_float);
    assert(tokens[13].kind == compiler::TokenKind::FloatLiteral);
    assert(tokens[13].floatValue == 2.5);

    // 15: char, 16: c, 17: =, 18: '\n', 19: ;
    assert(tokens[15].kind == compiler::TokenKind::Kw_char);
    assert(tokens[18].kind == compiler::TokenKind::CharLiteral);
    assert(tokens[18].charValue == '\n');

    std::cout << "[Test Passed] testLiteralsAndOperators\n";
}

int main() {
    std::cout << "Running Lexer unit tests...\n";
    testBasicTokens();
    testLiteralsAndOperators();
    std::cout << "All Lexer tests passed!\n";
    return 0;
}
