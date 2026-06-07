#pragma once
/// @file Parser.h
/// @brief Recursive descent parser for C++ subset.
///
/// Consumes a token stream from the Lexer and constructs an Abstract Syntax
/// Tree. Implements operator-precedence parsing (Pratt parsing) for expressions
/// and recursive descent for statements and declarations.

#include "AST.h"
#include "../lexer/Lexer.h"
#include <functional>

namespace compiler {

class Parser {
public:
    /// Construct a parser from a lexer.
    explicit Parser(Lexer& lexer);

    /// Parse the entire translation unit and return the root AST node.
    [[nodiscard]] std::unique_ptr<TranslationUnit> parseTranslationUnit();

private:
    // ── Token management ──
    Token advance();
    [[nodiscard]] const Token& current() const;
    [[nodiscard]] const Token& peek();
    bool check(TokenKind kind);
    bool match(TokenKind kind);
    Token expect(TokenKind kind, const std::string& errorMsg);
    void synchronize();  // Error recovery: skip to next statement boundary

    // ── Top-level declarations ──
    ASTNodePtr parseDeclaration();
    std::unique_ptr<FunctionDecl> parseFunctionDecl(TypeSpec returnType, const std::string& name);
    std::unique_ptr<ExternDecl> parseExternDecl();
    std::vector<ParamDecl> parseParameterList(bool& isVariadic);
    void skipPreprocessorDirective();

    // ── Type parsing ──
    TypeSpec parseTypeSpec();
    bool isTypeKeyword(TokenKind kind) const;

    // ── Statements ──
    StmtPtr parseStatement();
    std::unique_ptr<CompoundStmt> parseCompoundStmt();
    StmtPtr parseVarDeclStmt(TypeSpec type, const std::string& name);
    StmtPtr parseIfStmt();
    StmtPtr parseWhileStmt();
    StmtPtr parseForStmt();
    StmtPtr parseReturnStmt();
    StmtPtr parseBreakStmt();
    StmtPtr parseContinueStmt();
    StmtPtr parseExpressionStmt();

    // ── Expressions (Pratt parsing / precedence climbing) ──
    ExprPtr parseExpression();
    ExprPtr parseAssignment();
    ExprPtr parseLogicalOr();
    ExprPtr parseLogicalAnd();
    ExprPtr parseBitwiseOr();
    ExprPtr parseBitwiseXor();
    ExprPtr parseBitwiseAnd();
    ExprPtr parseEquality();
    ExprPtr parseComparison();
    ExprPtr parseShift();
    ExprPtr parseAddition();
    ExprPtr parseMultiplication();
    ExprPtr parseUnary();
    ExprPtr parsePostfix();
    ExprPtr parsePrimary();

    // ── State ──
    Lexer&  lexer_;
    Token   currentToken_;
    Token   previousToken_;
    bool    hadError_  = false;
    bool    panicMode_ = false;
};

} // namespace compiler
