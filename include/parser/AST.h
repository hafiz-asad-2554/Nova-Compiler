#pragma once
/// @file AST.h
/// @brief Abstract Syntax Tree node definitions and Visitor interface.
///
/// Every syntactic construct in our C++ subset is represented as an AST node.
/// Traversal uses the Visitor Pattern for clean decoupling between the tree
/// structure and operations performed on it (semantic analysis, codegen, etc.).

#include "../common/SourceLocation.h"
#include <memory>
#include <string>
#include <vector>
#include <variant>

namespace compiler {

// ═══════════════════════════════════════════════════════════════════════════
// Forward declarations
// ═══════════════════════════════════════════════════════════════════════════

// Expressions
class IntLiteralExpr;
class FloatLiteralExpr;
class BoolLiteralExpr;
class CharLiteralExpr;
class StringLiteralExpr;
class NullptrLiteralExpr;
class IdentifierExpr;
class BinaryExpr;
class UnaryExpr;
class CallExpr;
class AssignExpr;
class ArrayAccessExpr;
class CastExpr;

// Statements
class ExprStmt;
class VarDeclStmt;
class ReturnStmt;
class IfStmt;
class WhileStmt;
class ForStmt;
class BreakStmt;
class ContinueStmt;
class CompoundStmt;

// Top-level declarations
class FunctionDecl;
class ExternDecl;
class TranslationUnit;

// Type representation
class TypeSpec;

// ═══════════════════════════════════════════════════════════════════════════
// Visitor Interface
// ═══════════════════════════════════════════════════════════════════════════

/// Base visitor interface — implement this to traverse the AST.
/// Each visit method returns void; use member variables to accumulate results.
class ASTVisitor {
public:
    virtual ~ASTVisitor() = default;

    // Expressions
    virtual void visit(IntLiteralExpr& node) = 0;
    virtual void visit(FloatLiteralExpr& node) = 0;
    virtual void visit(BoolLiteralExpr& node) = 0;
    virtual void visit(CharLiteralExpr& node) = 0;
    virtual void visit(StringLiteralExpr& node) = 0;
    virtual void visit(NullptrLiteralExpr& node) = 0;
    virtual void visit(IdentifierExpr& node) = 0;
    virtual void visit(BinaryExpr& node) = 0;
    virtual void visit(UnaryExpr& node) = 0;
    virtual void visit(CallExpr& node) = 0;
    virtual void visit(AssignExpr& node) = 0;

    // Statements
    virtual void visit(ExprStmt& node) = 0;
    virtual void visit(VarDeclStmt& node) = 0;
    virtual void visit(ReturnStmt& node) = 0;
    virtual void visit(IfStmt& node) = 0;
    virtual void visit(WhileStmt& node) = 0;
    virtual void visit(ForStmt& node) = 0;
    virtual void visit(BreakStmt& node) = 0;
    virtual void visit(ContinueStmt& node) = 0;
    virtual void visit(CompoundStmt& node) = 0;

    // Declarations
    virtual void visit(FunctionDecl& node) = 0;
    virtual void visit(ExternDecl& node) = 0;
    virtual void visit(TranslationUnit& node) = 0;
};

// ═══════════════════════════════════════════════════════════════════════════
// Base AST Node
// ═══════════════════════════════════════════════════════════════════════════

/// Base class for all AST nodes.
class ASTNode {
public:
    SourceLocation location;

    explicit ASTNode(SourceLocation loc) : location(std::move(loc)) {}
    virtual ~ASTNode() = default;

    /// Accept a visitor (double dispatch).
    virtual void accept(ASTVisitor& visitor) = 0;
};

using ASTNodePtr = std::unique_ptr<ASTNode>;

// ═══════════════════════════════════════════════════════════════════════════
// Type Specification
// ═══════════════════════════════════════════════════════════════════════════

/// Represents a type in the source language.
enum class BaseType {
    Int,
    Float,
    Double,
    Char,
    Bool,
    Void,
    String,
    Unknown
};

/// Convert BaseType to its string representation.
[[nodiscard]] const char* baseTypeToString(BaseType type);

/// Convert a type keyword string to BaseType.
[[nodiscard]] BaseType stringToBaseType(const std::string& name);

/// Full type specification (base type + qualifiers).
struct TypeSpec {
    BaseType    base       = BaseType::Unknown;
    bool        isConst    = false;
    bool        isPointer  = false;
    bool        isArray    = false;
    int         arraySize  = 0;

    [[nodiscard]] std::string toString() const;
    [[nodiscard]] bool isNumeric() const;
    [[nodiscard]] bool isIntegral() const;
    [[nodiscard]] bool isFloatingPoint() const;
    [[nodiscard]] bool operator==(const TypeSpec& other) const;
    [[nodiscard]] bool operator!=(const TypeSpec& other) const;
    [[nodiscard]] bool isCompatibleWith(const TypeSpec& other) const;
};

// ═══════════════════════════════════════════════════════════════════════════
// Expression Nodes
// ═══════════════════════════════════════════════════════════════════════════

/// Base class for all expressions.
class Expr : public ASTNode {
public:
    TypeSpec resolvedType;  // Filled in by semantic analysis
    using ASTNode::ASTNode;
};

using ExprPtr = std::unique_ptr<Expr>;

/// Integer literal: 42, 0xFF, 0b1010
class IntLiteralExpr : public Expr {
public:
    int64_t value;

    IntLiteralExpr(int64_t val, SourceLocation loc)
        : Expr(std::move(loc)), value(val) {
        resolvedType.base = BaseType::Int;
    }

    void accept(ASTVisitor& visitor) override { visitor.visit(*this); }
};

/// Floating-point literal: 3.14, 1.0e-5
class FloatLiteralExpr : public Expr {
public:
    double value;

    FloatLiteralExpr(double val, SourceLocation loc)
        : Expr(std::move(loc)), value(val) {
        resolvedType.base = BaseType::Double;
    }

    void accept(ASTVisitor& visitor) override { visitor.visit(*this); }
};

/// Boolean literal: true, false
class BoolLiteralExpr : public Expr {
public:
    bool value;

    BoolLiteralExpr(bool val, SourceLocation loc)
        : Expr(std::move(loc)), value(val) {
        resolvedType.base = BaseType::Bool;
    }

    void accept(ASTVisitor& visitor) override { visitor.visit(*this); }
};

/// Character literal: 'a', '\n'
class CharLiteralExpr : public Expr {
public:
    char value;

    CharLiteralExpr(char val, SourceLocation loc)
        : Expr(std::move(loc)), value(val) {
        resolvedType.base = BaseType::Char;
    }

    void accept(ASTVisitor& visitor) override { visitor.visit(*this); }
};

/// String literal: "hello world"
class StringLiteralExpr : public Expr {
public:
    std::string value;

    StringLiteralExpr(std::string val, SourceLocation loc)
        : Expr(std::move(loc)), value(std::move(val)) {
        resolvedType.base = BaseType::String;
    }

    void accept(ASTVisitor& visitor) override { visitor.visit(*this); }
};

/// nullptr literal
class NullptrLiteralExpr : public Expr {
public:
    explicit NullptrLiteralExpr(SourceLocation loc) : Expr(std::move(loc)) {
        resolvedType.base = BaseType::Void;
        resolvedType.isPointer = true;
    }

    void accept(ASTVisitor& visitor) override { visitor.visit(*this); }
};

/// Identifier expression: references a variable or function name.
class IdentifierExpr : public Expr {
public:
    std::string name;

    IdentifierExpr(std::string name, SourceLocation loc)
        : Expr(std::move(loc)), name(std::move(name)) {}

    void accept(ASTVisitor& visitor) override { visitor.visit(*this); }
};

/// Binary operator expression: a + b, x == y
enum class BinaryOp {
    Add, Sub, Mul, Div, Mod,
    Equal, NotEqual,
    Less, Greater, LessEqual, GreaterEqual,
    LogicalAnd, LogicalOr,
    BitwiseAnd, BitwiseOr, BitwiseXor,
    ShiftLeft, ShiftRight
};

[[nodiscard]] const char* binaryOpToString(BinaryOp op);

class BinaryExpr : public Expr {
public:
    BinaryOp op;
    ExprPtr  left;
    ExprPtr  right;

    BinaryExpr(BinaryOp op, ExprPtr lhs, ExprPtr rhs, SourceLocation loc)
        : Expr(std::move(loc)), op(op),
          left(std::move(lhs)), right(std::move(rhs)) {}

    void accept(ASTVisitor& visitor) override { visitor.visit(*this); }
};

/// Unary operator expression: -x, !flag
enum class UnaryOp {
    Negate,     // -
    LogicalNot, // !
    BitwiseNot, // ~
    PreInc,     // ++x
    PreDec,     // --x
    PostInc,    // x++
    PostDec     // x--
};

[[nodiscard]] const char* unaryOpToString(UnaryOp op);

class UnaryExpr : public Expr {
public:
    UnaryOp op;
    ExprPtr operand;

    UnaryExpr(UnaryOp op, ExprPtr operand, SourceLocation loc)
        : Expr(std::move(loc)), op(op), operand(std::move(operand)) {}

    void accept(ASTVisitor& visitor) override { visitor.visit(*this); }
};

/// Function call expression: foo(a, b, c)
class CallExpr : public Expr {
public:
    std::string          callee;    // Function name
    std::vector<ExprPtr> arguments;

    CallExpr(std::string callee, std::vector<ExprPtr> args, SourceLocation loc)
        : Expr(std::move(loc)), callee(std::move(callee)),
          arguments(std::move(args)) {}

    void accept(ASTVisitor& visitor) override { visitor.visit(*this); }
};

/// Assignment expression: x = 5
class AssignExpr : public Expr {
public:
    std::string target;
    ExprPtr     value;

    AssignExpr(std::string target, ExprPtr value, SourceLocation loc)
        : Expr(std::move(loc)), target(std::move(target)),
          value(std::move(value)) {}

    void accept(ASTVisitor& visitor) override { visitor.visit(*this); }
};

// ═══════════════════════════════════════════════════════════════════════════
// Statement Nodes
// ═══════════════════════════════════════════════════════════════════════════

/// Base class for all statements.
class Stmt : public ASTNode {
public:
    using ASTNode::ASTNode;
};

using StmtPtr = std::unique_ptr<Stmt>;

/// Expression statement: an expression followed by ';'
class ExprStmt : public Stmt {
public:
    ExprPtr expression;

    ExprStmt(ExprPtr expr, SourceLocation loc)
        : Stmt(std::move(loc)), expression(std::move(expr)) {}

    void accept(ASTVisitor& visitor) override { visitor.visit(*this); }
};

/// Variable declaration: int x = 5;
class VarDeclStmt : public Stmt {
public:
    TypeSpec    type;
    std::string name;
    ExprPtr     initializer;  // May be nullptr

    VarDeclStmt(TypeSpec type, std::string name, ExprPtr init, SourceLocation loc)
        : Stmt(std::move(loc)), type(std::move(type)),
          name(std::move(name)), initializer(std::move(init)) {}

    void accept(ASTVisitor& visitor) override { visitor.visit(*this); }
};

/// Return statement: return expr;
class ReturnStmt : public Stmt {
public:
    ExprPtr value;  // May be nullptr for void returns

    ReturnStmt(ExprPtr val, SourceLocation loc)
        : Stmt(std::move(loc)), value(std::move(val)) {}

    void accept(ASTVisitor& visitor) override { visitor.visit(*this); }
};

/// If/else statement: if (cond) { ... } else { ... }
class IfStmt : public Stmt {
public:
    ExprPtr condition;
    StmtPtr thenBranch;
    StmtPtr elseBranch;  // May be nullptr

    IfStmt(ExprPtr cond, StmtPtr then, StmtPtr else_, SourceLocation loc)
        : Stmt(std::move(loc)), condition(std::move(cond)),
          thenBranch(std::move(then)), elseBranch(std::move(else_)) {}

    void accept(ASTVisitor& visitor) override { visitor.visit(*this); }
};

/// While loop: while (cond) { ... }
class WhileStmt : public Stmt {
public:
    ExprPtr condition;
    StmtPtr body;

    WhileStmt(ExprPtr cond, StmtPtr body, SourceLocation loc)
        : Stmt(std::move(loc)), condition(std::move(cond)),
          body(std::move(body)) {}

    void accept(ASTVisitor& visitor) override { visitor.visit(*this); }
};

/// For loop: for (init; cond; inc) { ... }
class ForStmt : public Stmt {
public:
    StmtPtr init;       // VarDeclStmt or ExprStmt
    ExprPtr condition;  // May be nullptr (infinite loop)
    ExprPtr increment;  // May be nullptr
    StmtPtr body;

    ForStmt(StmtPtr init, ExprPtr cond, ExprPtr inc, StmtPtr body, SourceLocation loc)
        : Stmt(std::move(loc)), init(std::move(init)),
          condition(std::move(cond)), increment(std::move(inc)),
          body(std::move(body)) {}

    void accept(ASTVisitor& visitor) override { visitor.visit(*this); }
};

/// Break statement
class BreakStmt : public Stmt {
public:
    explicit BreakStmt(SourceLocation loc) : Stmt(std::move(loc)) {}
    void accept(ASTVisitor& visitor) override { visitor.visit(*this); }
};

/// Continue statement
class ContinueStmt : public Stmt {
public:
    explicit ContinueStmt(SourceLocation loc) : Stmt(std::move(loc)) {}
    void accept(ASTVisitor& visitor) override { visitor.visit(*this); }
};

/// Compound statement (block): { stmt1; stmt2; ... }
class CompoundStmt : public Stmt {
public:
    std::vector<StmtPtr> statements;

    CompoundStmt(std::vector<StmtPtr> stmts, SourceLocation loc)
        : Stmt(std::move(loc)), statements(std::move(stmts)) {}

    void accept(ASTVisitor& visitor) override { visitor.visit(*this); }
};

// ═══════════════════════════════════════════════════════════════════════════
// Top-Level Declaration Nodes
// ═══════════════════════════════════════════════════════════════════════════

/// A single function parameter.
struct ParamDecl {
    TypeSpec    type;
    std::string name;
    SourceLocation location;
};

/// Function declaration/definition.
class FunctionDecl : public ASTNode {
public:
    TypeSpec               returnType;
    std::string            name;
    std::vector<ParamDecl> params;
    std::unique_ptr<CompoundStmt> body;  // nullptr for forward declarations
    bool                   isVariadic = false;

    FunctionDecl(TypeSpec retType, std::string name,
                 std::vector<ParamDecl> params,
                 std::unique_ptr<CompoundStmt> body,
                 SourceLocation loc)
        : ASTNode(std::move(loc)), returnType(std::move(retType)),
          name(std::move(name)), params(std::move(params)),
          body(std::move(body)) {}

    void accept(ASTVisitor& visitor) override { visitor.visit(*this); }
};

/// External function declaration: extern "C" int printf(const char*, ...);
class ExternDecl : public ASTNode {
public:
    TypeSpec               returnType;
    std::string            name;
    std::vector<ParamDecl> params;
    bool                   isVariadic = false;

    ExternDecl(TypeSpec retType, std::string name,
               std::vector<ParamDecl> params,
               bool variadic, SourceLocation loc)
        : ASTNode(std::move(loc)), returnType(std::move(retType)),
          name(std::move(name)), params(std::move(params)),
          isVariadic(variadic) {}

    void accept(ASTVisitor& visitor) override { visitor.visit(*this); }
};

/// The root of the AST — represents an entire translation unit (source file).
class TranslationUnit : public ASTNode {
public:
    std::vector<ASTNodePtr> declarations;

    explicit TranslationUnit(SourceLocation loc) : ASTNode(std::move(loc)) {}

    void accept(ASTVisitor& visitor) override { visitor.visit(*this); }
};

} // namespace compiler
