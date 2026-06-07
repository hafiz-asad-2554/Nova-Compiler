/// @file Lexer.cpp
/// @brief Complete handwritten lexer for C++ subset.

#include "lexer/Lexer.h"
#include "common/Error.h"
#include <cctype>
#include <cstdlib>
#include <sstream>

namespace compiler {

Lexer::Lexer(std::string source, std::string filename)
    : source_(std::move(source)), filename_(std::move(filename)) {}

bool Lexer::isAtEnd() const {
    return pos_ >= source_.size();
}

char Lexer::current() const {
    if (isAtEnd()) return '\0';
    return source_[pos_];
}

char Lexer::peek() const {
    if (pos_ + 1 >= source_.size()) return '\0';
    return source_[pos_ + 1];
}

char Lexer::peekNext() const {
    if (pos_ + 2 >= source_.size()) return '\0';
    return source_[pos_ + 2];
}

char Lexer::advance() {
    char c = current();
    pos_++;
    if (c == '\n') {
        line_++;
        column_ = 1;
    } else {
        column_++;
    }
    return c;
}

bool Lexer::match(char expected) {
    if (current() == expected) {
        advance();
        return true;
    }
    return false;
}

SourceLocation Lexer::currentLocation() const {
    return SourceLocation(filename_, line_, column_);
}

void Lexer::skipWhitespace() {
    while (!isAtEnd() && std::isspace(static_cast<unsigned char>(current()))) {
        advance();
    }
}

void Lexer::skipLineComment() {
    // Already consumed '//'
    while (!isAtEnd() && current() != '\n') {
        advance();
    }
}

void Lexer::skipBlockComment() {
    // Already consumed '/*'
    auto loc = currentLocation();
    while (!isAtEnd()) {
        if (current() == '*' && peek() == '/') {
            advance(); // consume '*'
            advance(); // consume '/'
            return;
        }
        advance();
    }
    DiagnosticEngine::instance().error(loc, "unterminated block comment");
}

Token Lexer::makeToken(TokenKind kind, const std::string& lexeme) {
    return Token(kind, lexeme, currentLocation());
}

Token Lexer::makeToken(TokenKind kind) {
    return Token(kind, std::string(1, source_[pos_ - 1]), currentLocation());
}

char Lexer::processEscapeSequence() {
    advance(); // consume backslash
    char c = current();
    advance();
    switch (c) {
        case 'n':  return '\n';
        case 't':  return '\t';
        case 'r':  return '\r';
        case '\\': return '\\';
        case '\'': return '\'';
        case '"':  return '"';
        case '0':  return '\0';
        case 'a':  return '\a';
        case 'b':  return '\b';
        case 'f':  return '\f';
        case 'v':  return '\v';
        default:
            DiagnosticEngine::instance().warning(
                currentLocation(),
                std::string("unknown escape sequence '\\") + c + "'");
            return c;
    }
}

Token Lexer::scanNumber() {
    auto loc = currentLocation();
    std::string num;
    bool isFloat = false;

    // Handle hex: 0x...
    if (current() == '0' && (peek() == 'x' || peek() == 'X')) {
        num += advance(); // '0'
        num += advance(); // 'x'
        while (!isAtEnd() && std::isxdigit(static_cast<unsigned char>(current()))) {
            num += advance();
        }
        Token tok(TokenKind::IntLiteral, num, loc);
        tok.intValue = std::strtoll(num.c_str(), nullptr, 16);
        return tok;
    }

    // Handle binary: 0b...
    if (current() == '0' && (peek() == 'b' || peek() == 'B')) {
        num += advance(); // '0'
        num += advance(); // 'b'
        while (!isAtEnd() && (current() == '0' || current() == '1')) {
            num += advance();
        }
        Token tok(TokenKind::IntLiteral, num, loc);
        tok.intValue = std::strtoll(num.c_str() + 2, nullptr, 2);
        return tok;
    }

    // Decimal or float
    while (!isAtEnd() && std::isdigit(static_cast<unsigned char>(current()))) {
        num += advance();
    }

    if (current() == '.' && std::isdigit(static_cast<unsigned char>(peek()))) {
        isFloat = true;
        num += advance(); // '.'
        while (!isAtEnd() && std::isdigit(static_cast<unsigned char>(current()))) {
            num += advance();
        }
    }

    // Scientific notation
    if (current() == 'e' || current() == 'E') {
        isFloat = true;
        num += advance();
        if (current() == '+' || current() == '-') {
            num += advance();
        }
        while (!isAtEnd() && std::isdigit(static_cast<unsigned char>(current()))) {
            num += advance();
        }
    }

    // Float suffix
    if (current() == 'f' || current() == 'F') {
        isFloat = true;
        advance(); // consume suffix, don't add to num
    }

    if (isFloat) {
        Token tok(TokenKind::FloatLiteral, num, loc);
        tok.floatValue = std::strtod(num.c_str(), nullptr);
        return tok;
    }

    Token tok(TokenKind::IntLiteral, num, loc);
    tok.intValue = std::strtoll(num.c_str(), nullptr, 10);
    return tok;
}

Token Lexer::scanIdentifierOrKeyword() {
    auto loc = currentLocation();
    std::string word;

    while (!isAtEnd() && (std::isalnum(static_cast<unsigned char>(current()))
                          || current() == '_')) {
        word += advance();
    }

    // Check for boolean literals
    if (word == "true") {
        Token tok(TokenKind::BoolLiteral, word, loc);
        tok.intValue = 1;
        return tok;
    }
    if (word == "false") {
        Token tok(TokenKind::BoolLiteral, word, loc);
        tok.intValue = 0;
        return tok;
    }

    TokenKind kind = KeywordTable::instance().lookup(word);
    return Token(kind, word, loc);
}

Token Lexer::scanString() {
    auto loc = currentLocation();
    advance(); // consume opening '"'
    std::string value;

    while (!isAtEnd() && current() != '"') {
        if (current() == '\\') {
            value += processEscapeSequence();
        } else if (current() == '\n') {
            DiagnosticEngine::instance().error(loc, "unterminated string literal");
            break;
        } else {
            value += advance();
        }
    }

    if (!isAtEnd()) {
        advance(); // consume closing '"'
    } else {
        DiagnosticEngine::instance().error(loc, "unterminated string literal");
    }

    Token tok(TokenKind::StringLiteral, value, loc);
    return tok;
}

Token Lexer::scanCharLiteral() {
    auto loc = currentLocation();
    advance(); // consume opening '\''
    char value = '\0';

    if (current() == '\\') {
        value = processEscapeSequence();
    } else if (current() != '\'') {
        value = advance();
    }

    if (current() != '\'') {
        DiagnosticEngine::instance().error(loc, "unterminated character literal");
    } else {
        advance(); // consume closing '\''
    }

    Token tok(TokenKind::CharLiteral, std::string(1, value), loc);
    tok.charValue = value;
    return tok;
}

Token Lexer::scanPreprocessorDirective() {
    auto loc = currentLocation();
    advance(); // consume '#'

    // Skip whitespace after #
    while (!isAtEnd() && current() == ' ') {
        advance();
    }

    // Read directive name
    std::string directive;
    while (!isAtEnd() && std::isalpha(static_cast<unsigned char>(current()))) {
        directive += advance();
    }

    // Skip rest of the line (we don't process preprocessor directives)
    std::string rest;
    while (!isAtEnd() && current() != '\n') {
        rest += advance();
    }

    if (directive == "include") {
        return Token(TokenKind::Kw_include, "#include" + rest, loc);
    } else if (directive == "define") {
        return Token(TokenKind::Kw_define, "#define" + rest, loc);
    }

    // For other preprocessor directives, return as hash
    return Token(TokenKind::Hash, "#" + directive + rest, loc);
}

Token Lexer::nextToken() {
    if (hasPeeked_) {
        hasPeeked_ = false;
        return std::move(peekedToken_);
    }

    skipWhitespace();

    if (isAtEnd()) {
        return Token(TokenKind::Eof, "", currentLocation());
    }

    auto loc = currentLocation();
    char c = current();

    // ── Preprocessor ──
    if (c == '#') {
        return scanPreprocessorDirective();
    }

    // ── Numbers ──
    if (std::isdigit(static_cast<unsigned char>(c))) {
        return scanNumber();
    }

    // ── Identifiers and keywords ──
    if (std::isalpha(static_cast<unsigned char>(c)) || c == '_') {
        return scanIdentifierOrKeyword();
    }

    // ── String literals ──
    if (c == '"') {
        return scanString();
    }

    // ── Character literals ──
    if (c == '\'') {
        return scanCharLiteral();
    }

    // ── Operators and punctuation ──
    advance(); // consume the character

    switch (c) {
        case '+':
            if (match('+')) return Token(TokenKind::PlusPlus, "++", loc);
            if (match('=')) return Token(TokenKind::PlusAssign, "+=", loc);
            return Token(TokenKind::Plus, "+", loc);
        case '-':
            if (match('-')) return Token(TokenKind::MinusMinus, "--", loc);
            if (match('=')) return Token(TokenKind::MinusAssign, "-=", loc);
            if (match('>')) return Token(TokenKind::Arrow, "->", loc);
            return Token(TokenKind::Minus, "-", loc);
        case '*':
            if (match('=')) return Token(TokenKind::StarAssign, "*=", loc);
            return Token(TokenKind::Star, "*", loc);
        case '/':
            if (current() == '/') { advance(); skipLineComment(); return nextToken(); }
            if (current() == '*') { advance(); skipBlockComment(); return nextToken(); }
            if (match('=')) return Token(TokenKind::SlashAssign, "/=", loc);
            return Token(TokenKind::Slash, "/", loc);
        case '%':
            if (match('=')) return Token(TokenKind::PercentAssign, "%=", loc);
            return Token(TokenKind::Percent, "%", loc);
        case '=':
            if (match('=')) return Token(TokenKind::EqualEqual, "==", loc);
            return Token(TokenKind::Assign, "=", loc);
        case '!':
            if (match('=')) return Token(TokenKind::NotEqual, "!=", loc);
            return Token(TokenKind::LogicalNot, "!", loc);
        case '<':
            if (match('<')) return Token(TokenKind::ShiftLeft, "<<", loc);
            if (match('=')) return Token(TokenKind::LessEqual, "<=", loc);
            return Token(TokenKind::Less, "<", loc);
        case '>':
            if (match('>')) return Token(TokenKind::ShiftRight, ">>", loc);
            if (match('=')) return Token(TokenKind::GreaterEqual, ">=", loc);
            return Token(TokenKind::Greater, ">", loc);
        case '&':
            if (match('&')) return Token(TokenKind::LogicalAnd, "&&", loc);
            return Token(TokenKind::BitwiseAnd, "&", loc);
        case '|':
            if (match('|')) return Token(TokenKind::LogicalOr, "||", loc);
            return Token(TokenKind::BitwiseOr, "|", loc);
        case '^':
            return Token(TokenKind::BitwiseXor, "^", loc);
        case '~':
            return Token(TokenKind::BitwiseNot, "~", loc);
        case ':':
            if (match(':')) return Token(TokenKind::ScopeResolution, "::", loc);
            return Token(TokenKind::Colon, ":", loc);
        case '?':
            return Token(TokenKind::QuestionMark, "?", loc);
        case '.':
            return Token(TokenKind::Dot, ".", loc);
        case ';':
            return Token(TokenKind::Semicolon, ";", loc);
        case ',':
            return Token(TokenKind::Comma, ",", loc);
        case '(':
            return Token(TokenKind::LeftParen, "(", loc);
        case ')':
            return Token(TokenKind::RightParen, ")", loc);
        case '{':
            return Token(TokenKind::LeftBrace, "{", loc);
        case '}':
            return Token(TokenKind::RightBrace, "}", loc);
        case '[':
            return Token(TokenKind::LeftBracket, "[", loc);
        case ']':
            return Token(TokenKind::RightBracket, "]", loc);
        default:
            DiagnosticEngine::instance().error(
                loc, std::string("unexpected character '") + c + "'");
            return Token(TokenKind::Unknown, std::string(1, c), loc);
    }
}

const Token& Lexer::peekToken() {
    if (!hasPeeked_) {
        peekedToken_ = nextToken();
        hasPeeked_ = true;
    }
    return peekedToken_;
}

std::vector<Token> Lexer::tokenize() {
    std::vector<Token> tokens;
    while (true) {
        Token tok = nextToken();
        tokens.push_back(tok);
        if (tok.kind == TokenKind::Eof) break;
    }
    return tokens;
}

} // namespace compiler
