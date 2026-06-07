#pragma once
/// @file Lexer.h
/// @brief Handwritten lexical analyzer for C++ source code.
///
/// Reads a source file character-by-character and produces a stream of Tokens.
/// Handles comments, string/char literals, numeric literals, identifiers,
/// keywords, operators, and preprocessor directives.

#include "Token.h"
#include <string>
#include <vector>

namespace compiler {

class Lexer {
public:
    /// Construct a lexer for the given source code and filename.
    explicit Lexer(std::string source, std::string filename = "<stdin>");

    /// Tokenize the entire source and return the token stream.
    [[nodiscard]] std::vector<Token> tokenize();

    /// Get the next token from the source.
    [[nodiscard]] Token nextToken();

    /// Peek at the next token without consuming it.
    [[nodiscard]] const Token& peekToken();

    /// Check if we've reached the end of source.
    [[nodiscard]] bool isAtEnd() const;

private:
    // ── Character-level helpers ──
    [[nodiscard]] char current() const;
    [[nodiscard]] char peek() const;
    [[nodiscard]] char peekNext() const;
    char advance();
    bool match(char expected);
    void skipWhitespace();
    void skipLineComment();
    void skipBlockComment();

    // ── Token scanners ──
    Token scanNumber();
    Token scanIdentifierOrKeyword();
    Token scanString();
    Token scanCharLiteral();
    Token scanPreprocessorDirective();

    // ── Helpers ──
    Token makeToken(TokenKind kind, const std::string& lexeme);
    Token makeToken(TokenKind kind);
    [[nodiscard]] SourceLocation currentLocation() const;
    char processEscapeSequence();

    // ── State ──
    std::string source_;
    std::string filename_;
    size_t      pos_    = 0;     // Current position in source
    uint32_t    line_   = 1;     // Current line number
    uint32_t    column_ = 1;     // Current column number

    // Lookahead cache
    bool        hasPeeked_ = false;
    Token       peekedToken_;
};

} // namespace compiler
