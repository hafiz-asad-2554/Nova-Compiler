#pragma once
/// @file Token.h
/// @brief Token types and the Token class for lexical analysis.

#include "../common/SourceLocation.h"
#include <string>
#include <unordered_map>

namespace compiler {

/// Every distinct token kind recognized by the lexer.
enum class TokenKind {
    // ── End of file ──
    Eof,

    // ── Literals ──
    IntLiteral,       // 42
    FloatLiteral,     // 3.14
    CharLiteral,      // 'a'
    StringLiteral,    // "hello"
    BoolLiteral,      // true, false

    // ── Identifiers ──
    Identifier,       // variableName, functionName

    // ── C++ Keywords ──
    Kw_int,
    Kw_float,
    Kw_double,
    Kw_char,
    Kw_bool,
    Kw_void,
    Kw_string,        // std::string shorthand
    Kw_if,
    Kw_else,
    Kw_while,
    Kw_for,
    Kw_do,
    Kw_return,
    Kw_break,
    Kw_continue,
    Kw_true,
    Kw_false,
    Kw_const,
    Kw_class,
    Kw_struct,
    Kw_namespace,
    Kw_using,
    Kw_include,       // Preprocessor #include
    Kw_define,        // Preprocessor #define
    Kw_extern,
    Kw_static,
    Kw_nullptr,

    // ── Operators ──
    Plus,             // +
    Minus,            // -
    Star,             // *
    Slash,            // /
    Percent,          // %
    Assign,           // =
    PlusAssign,       // +=
    MinusAssign,      // -=
    StarAssign,       // *=
    SlashAssign,      // /=
    PercentAssign,    // %=
    PlusPlus,         // ++
    MinusMinus,       // --
    EqualEqual,       // ==
    NotEqual,         // !=
    Less,             // <
    Greater,          // >
    LessEqual,        // <=
    GreaterEqual,     // >=
    LogicalAnd,       // &&
    LogicalOr,        // ||
    LogicalNot,       // !
    BitwiseAnd,       // &
    BitwiseOr,        // |
    BitwiseXor,       // ^
    BitwiseNot,       // ~
    ShiftLeft,        // <<
    ShiftRight,       // >>
    Arrow,            // ->
    Dot,              // .
    ScopeResolution,  // ::
    QuestionMark,     // ?
    Colon,            // :

    // ── Punctuation ──
    Semicolon,        // ;
    Comma,            // ,
    LeftParen,        // (
    RightParen,       // )
    LeftBrace,        // {
    RightBrace,       // }
    LeftBracket,      // [
    RightBracket,     // ]
    Hash,             // #

    // ── Special ──
    Unknown           // Unrecognized character
};

/// Convert a TokenKind to its human-readable name.
[[nodiscard]] const char* tokenKindToString(TokenKind kind);

/// A single token produced by the lexer.
struct Token {
    TokenKind      kind     = TokenKind::Eof;
    std::string    lexeme;                      // The raw text of the token
    SourceLocation location;                    // Where it appeared in the source

    // Literal values (populated based on kind)
    int64_t        intValue    = 0;
    double         floatValue  = 0.0;
    char           charValue   = '\0';

    Token() = default;
    Token(TokenKind k, std::string lex, SourceLocation loc)
        : kind(k), lexeme(std::move(lex)), location(std::move(loc)) {}

    /// Checks if this token is of the given kind.
    [[nodiscard]] bool is(TokenKind k) const { return kind == k; }

    /// Checks if this token is NOT of the given kind.
    [[nodiscard]] bool isNot(TokenKind k) const { return kind != k; }

    /// Checks if this token is a type keyword.
    [[nodiscard]] bool isTypeKeyword() const;

    /// Human-readable representation for debugging.
    [[nodiscard]] std::string toString() const;
};

/// Global keyword lookup table — maps keyword strings to their TokenKind.
class KeywordTable {
public:
    static const KeywordTable& instance();

    /// Returns the TokenKind for a keyword, or TokenKind::Identifier if not a keyword.
    [[nodiscard]] TokenKind lookup(const std::string& word) const;

private:
    KeywordTable();
    std::unordered_map<std::string, TokenKind> keywords_;
};

} // namespace compiler
