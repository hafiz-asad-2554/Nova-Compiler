#pragma once
/// @file SemanticAnalyzer.h
/// @brief Semantic analysis pass over the AST.

#include "../parser/AST.h"
#include "SymbolTable.h"
#include "../common/Error.h"

namespace compiler {

class SemanticAnalyzer : public ASTVisitor {
public:
    SemanticAnalyzer();
    bool analyze(TranslationUnit& unit);

    void visit(IntLiteralExpr& node) override;
    void visit(FloatLiteralExpr& node) override;
    void visit(BoolLiteralExpr& node) override;
    void visit(CharLiteralExpr& node) override;
    void visit(StringLiteralExpr& node) override;
    void visit(NullptrLiteralExpr& node) override;
    void visit(IdentifierExpr& node) override;
    void visit(BinaryExpr& node) override;
    void visit(UnaryExpr& node) override;
    void visit(CallExpr& node) override;
    void visit(AssignExpr& node) override;
    void visit(ExprStmt& node) override;
    void visit(VarDeclStmt& node) override;
    void visit(ReturnStmt& node) override;
    void visit(IfStmt& node) override;
    void visit(WhileStmt& node) override;
    void visit(ForStmt& node) override;
    void visit(BreakStmt& node) override;
    void visit(ContinueStmt& node) override;
    void visit(CompoundStmt& node) override;
    void visit(FunctionDecl& node) override;
    void visit(ExternDecl& node) override;
    void visit(TranslationUnit& node) override;

private:
    void registerBuiltins();
    TypeSpec promoteTypes(const TypeSpec& left, const TypeSpec& right, const SourceLocation& loc);
    bool isImplicitlyConvertible(const TypeSpec& from, const TypeSpec& to) const;

    SymbolTable symbolTable_;
    TypeSpec    lastExprType_;
};

} // namespace compiler
