/// @file Token.cpp
/// @brief Token and keyword table implementation.

#include "lexer/Token.h"

namespace compiler {

const char* tokenKindToString(TokenKind kind) {
    switch (kind) {
        case TokenKind::Eof:           return "EOF";
        case TokenKind::IntLiteral:    return "IntLiteral";
        case TokenKind::FloatLiteral:  return "FloatLiteral";
        case TokenKind::CharLiteral:   return "CharLiteral";
        case TokenKind::StringLiteral: return "StringLiteral";
        case TokenKind::BoolLiteral:   return "BoolLiteral";
        case TokenKind::Identifier:    return "Identifier";
        case TokenKind::Kw_int:        return "int";
        case TokenKind::Kw_float:      return "float";
        case TokenKind::Kw_double:     return "double";
        case TokenKind::Kw_char:       return "char";
        case TokenKind::Kw_bool:       return "bool";
        case TokenKind::Kw_void:       return "void";
        case TokenKind::Kw_string:     return "string";
        case TokenKind::Kw_if:         return "if";
        case TokenKind::Kw_else:       return "else";
        case TokenKind::Kw_while:      return "while";
        case TokenKind::Kw_for:        return "for";
        case TokenKind::Kw_do:         return "do";
        case TokenKind::Kw_return:     return "return";
        case TokenKind::Kw_break:      return "break";
        case TokenKind::Kw_continue:   return "continue";
        case TokenKind::Kw_true:       return "true";
        case TokenKind::Kw_false:      return "false";
        case TokenKind::Kw_const:      return "const";
        case TokenKind::Kw_class:      return "class";
        case TokenKind::Kw_struct:     return "struct";
        case TokenKind::Kw_namespace:  return "namespace";
        case TokenKind::Kw_using:      return "using";
        case TokenKind::Kw_include:    return "#include";
        case TokenKind::Kw_define:     return "#define";
        case TokenKind::Kw_extern:     return "extern";
        case TokenKind::Kw_static:     return "static";
        case TokenKind::Kw_nullptr:    return "nullptr";
        case TokenKind::Plus:          return "+";
        case TokenKind::Minus:         return "-";
        case TokenKind::Star:          return "*";
        case TokenKind::Slash:         return "/";
        case TokenKind::Percent:       return "%";
        case TokenKind::Assign:        return "=";
        case TokenKind::PlusAssign:    return "+=";
        case TokenKind::MinusAssign:   return "-=";
        case TokenKind::StarAssign:    return "*=";
        case TokenKind::SlashAssign:   return "/=";
        case TokenKind::PercentAssign: return "%=";
        case TokenKind::PlusPlus:      return "++";
        case TokenKind::MinusMinus:    return "--";
        case TokenKind::EqualEqual:    return "==";
        case TokenKind::NotEqual:      return "!=";
        case TokenKind::Less:          return "<";
        case TokenKind::Greater:       return ">";
        case TokenKind::LessEqual:     return "<=";
        case TokenKind::GreaterEqual:  return ">=";
        case TokenKind::LogicalAnd:    return "&&";
        case TokenKind::LogicalOr:     return "||";
        case TokenKind::LogicalNot:    return "!";
        case TokenKind::BitwiseAnd:    return "&";
        case TokenKind::BitwiseOr:     return "|";
        case TokenKind::BitwiseXor:    return "^";
        case TokenKind::BitwiseNot:    return "~";
        case TokenKind::ShiftLeft:     return "<<";
        case TokenKind::ShiftRight:    return ">>";
        case TokenKind::Arrow:         return "->";
        case TokenKind::Dot:           return ".";
        case TokenKind::ScopeResolution: return "::";
        case TokenKind::QuestionMark:  return "?";
        case TokenKind::Colon:         return ":";
        case TokenKind::Semicolon:     return ";";
        case TokenKind::Comma:         return ",";
        case TokenKind::LeftParen:     return "(";
        case TokenKind::RightParen:    return ")";
        case TokenKind::LeftBrace:     return "{";
        case TokenKind::RightBrace:    return "}";
        case TokenKind::LeftBracket:   return "[";
        case TokenKind::RightBracket:  return "]";
        case TokenKind::Hash:          return "#";
        case TokenKind::Unknown:       return "Unknown";
    }
    return "Unknown";
}

bool Token::isTypeKeyword() const {
    return kind == TokenKind::Kw_int || kind == TokenKind::Kw_float ||
           kind == TokenKind::Kw_double || kind == TokenKind::Kw_char ||
           kind == TokenKind::Kw_bool || kind == TokenKind::Kw_void ||
           kind == TokenKind::Kw_string;
}

std::string Token::toString() const {
    return std::string(tokenKindToString(kind)) + " '" + lexeme + "' at " +
           location.toString();
}

// ── KeywordTable ──

const KeywordTable& KeywordTable::instance() {
    static KeywordTable table;
    return table;
}

TokenKind KeywordTable::lookup(const std::string& word) const {
    auto it = keywords_.find(word);
    if (it != keywords_.end()) {
        return it->second;
    }
    return TokenKind::Identifier;
}

KeywordTable::KeywordTable() {
    keywords_ = {
        {"int",       TokenKind::Kw_int},
        {"float",     TokenKind::Kw_float},
        {"double",    TokenKind::Kw_double},
        {"char",      TokenKind::Kw_char},
        {"bool",      TokenKind::Kw_bool},
        {"void",      TokenKind::Kw_void},
        {"string",    TokenKind::Kw_string},
        {"if",        TokenKind::Kw_if},
        {"else",      TokenKind::Kw_else},
        {"while",     TokenKind::Kw_while},
        {"for",       TokenKind::Kw_for},
        {"do",        TokenKind::Kw_do},
        {"return",    TokenKind::Kw_return},
        {"break",     TokenKind::Kw_break},
        {"continue",  TokenKind::Kw_continue},
        {"true",      TokenKind::Kw_true},
        {"false",     TokenKind::Kw_false},
        {"const",     TokenKind::Kw_const},
        {"class",     TokenKind::Kw_class},
        {"struct",    TokenKind::Kw_struct},
        {"namespace", TokenKind::Kw_namespace},
        {"using",     TokenKind::Kw_using},
        {"extern",    TokenKind::Kw_extern},
        {"static",    TokenKind::Kw_static},
        {"nullptr",   TokenKind::Kw_nullptr},
    };
}

} // namespace compiler
