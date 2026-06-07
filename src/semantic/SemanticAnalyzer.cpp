/// @file SemanticAnalyzer.cpp
/// @brief Complete semantic analysis implementation.

#include "semantic/SemanticAnalyzer.h"
#include <algorithm>

namespace compiler {

SemanticAnalyzer::SemanticAnalyzer() {
    registerBuiltins();
}

void SemanticAnalyzer::registerBuiltins() {
    // Register printf
    SymbolInfo printfInfo;
    printfInfo.name = "printf";
    printfInfo.isFunction = true;
    printfInfo.returnType.base = BaseType::Int;
    printfInfo.paramTypes.push_back({BaseType::String});
    printfInfo.isVariadic = true;
    printfInfo.isInitialized = true;
    symbolTable_.insert("printf", printfInfo);

    // Register scanf
    SymbolInfo scanfInfo;
    scanfInfo.name = "scanf";
    scanfInfo.isFunction = true;
    scanfInfo.returnType.base = BaseType::Int;
    scanfInfo.paramTypes.push_back({BaseType::String});
    scanfInfo.isVariadic = true;
    scanfInfo.isInitialized = true;
    symbolTable_.insert("scanf", scanfInfo);

    // Register puts
    SymbolInfo putsInfo;
    putsInfo.name = "puts";
    putsInfo.isFunction = true;
    putsInfo.returnType.base = BaseType::Int;
    putsInfo.paramTypes.push_back({BaseType::String});
    putsInfo.isInitialized = true;
    symbolTable_.insert("puts", putsInfo);
}

bool SemanticAnalyzer::analyze(TranslationUnit& unit) {
    unit.accept(*this);
    return !DiagnosticEngine::instance().hasErrors();
}

// ═══════════════════════════════════════════════════════════════════════════
// Expression Visitors
// ═══════════════════════════════════════════════════════════════════════════

void SemanticAnalyzer::visit(IntLiteralExpr& node) {
    node.resolvedType.base = BaseType::Int;
    lastExprType_ = node.resolvedType;
}

void SemanticAnalyzer::visit(FloatLiteralExpr& node) {
    node.resolvedType.base = BaseType::Double;
    lastExprType_ = node.resolvedType;
}

void SemanticAnalyzer::visit(BoolLiteralExpr& node) {
    node.resolvedType.base = BaseType::Bool;
    lastExprType_ = node.resolvedType;
}

void SemanticAnalyzer::visit(CharLiteralExpr& node) {
    node.resolvedType.base = BaseType::Char;
    lastExprType_ = node.resolvedType;
}

void SemanticAnalyzer::visit(StringLiteralExpr& node) {
    node.resolvedType.base = BaseType::String;
    lastExprType_ = node.resolvedType;
}

void SemanticAnalyzer::visit(NullptrLiteralExpr& node) {
    node.resolvedType.base = BaseType::Void;
    node.resolvedType.isPointer = true;
    lastExprType_ = node.resolvedType;
}

void SemanticAnalyzer::visit(IdentifierExpr& node) {
    auto* sym = symbolTable_.lookup(node.name);
    if (!sym) {
        DiagnosticEngine::instance().error(node.location,
            "undeclared identifier '" + node.name + "'");
        node.resolvedType.base = BaseType::Unknown;
    } else {
        node.resolvedType = sym->type;
    }
    lastExprType_ = node.resolvedType;
}

void SemanticAnalyzer::visit(BinaryExpr& node) {
    node.left->accept(*this);
    TypeSpec leftType = lastExprType_;

    node.right->accept(*this);
    TypeSpec rightType = lastExprType_;

    switch (node.op) {
        case BinaryOp::Add: case BinaryOp::Sub:
        case BinaryOp::Mul: case BinaryOp::Div: case BinaryOp::Mod:
            if (!leftType.isNumeric() || !rightType.isNumeric()) {
                DiagnosticEngine::instance().error(node.location,
                    "arithmetic operation requires numeric operands (got " +
                    leftType.toString() + " and " + rightType.toString() + ")");
            }
            node.resolvedType = promoteTypes(leftType, rightType, node.location);
            break;

        case BinaryOp::Equal: case BinaryOp::NotEqual:
        case BinaryOp::Less: case BinaryOp::Greater:
        case BinaryOp::LessEqual: case BinaryOp::GreaterEqual:
            if (!leftType.isCompatibleWith(rightType)) {
                DiagnosticEngine::instance().error(node.location,
                    "comparison between incompatible types " +
                    leftType.toString() + " and " + rightType.toString());
            }
            node.resolvedType.base = BaseType::Bool;
            break;

        case BinaryOp::LogicalAnd: case BinaryOp::LogicalOr:
            node.resolvedType.base = BaseType::Bool;
            break;

        case BinaryOp::BitwiseAnd: case BinaryOp::BitwiseOr:
        case BinaryOp::BitwiseXor:
        case BinaryOp::ShiftLeft: case BinaryOp::ShiftRight:
            if (!leftType.isIntegral() || !rightType.isIntegral()) {
                DiagnosticEngine::instance().error(node.location,
                    "bitwise operation requires integral operands");
            }
            node.resolvedType.base = BaseType::Int;
            break;
    }

    lastExprType_ = node.resolvedType;
}

void SemanticAnalyzer::visit(UnaryExpr& node) {
    node.operand->accept(*this);
    TypeSpec operandType = lastExprType_;

    switch (node.op) {
        case UnaryOp::Negate:
            if (!operandType.isNumeric()) {
                DiagnosticEngine::instance().error(node.location,
                    "unary '-' requires numeric operand");
            }
            node.resolvedType = operandType;
            break;
        case UnaryOp::LogicalNot:
            node.resolvedType.base = BaseType::Bool;
            break;
        case UnaryOp::BitwiseNot:
            if (!operandType.isIntegral()) {
                DiagnosticEngine::instance().error(node.location,
                    "bitwise '~' requires integral operand");
            }
            node.resolvedType = operandType;
            break;
        case UnaryOp::PreInc: case UnaryOp::PreDec:
        case UnaryOp::PostInc: case UnaryOp::PostDec:
            if (!operandType.isNumeric()) {
                DiagnosticEngine::instance().error(node.location,
                    "increment/decrement requires numeric operand");
            }
            node.resolvedType = operandType;
            break;
    }

    lastExprType_ = node.resolvedType;
}

void SemanticAnalyzer::visit(CallExpr& node) {
    auto* sym = symbolTable_.lookup(node.callee);
    if (!sym) {
        DiagnosticEngine::instance().error(node.location,
            "call to undeclared function '" + node.callee + "'");
        node.resolvedType.base = BaseType::Unknown;
        lastExprType_ = node.resolvedType;
        return;
    }

    if (!sym->isFunction) {
        DiagnosticEngine::instance().error(node.location,
            "'" + node.callee + "' is not a function");
        node.resolvedType.base = BaseType::Unknown;
        lastExprType_ = node.resolvedType;
        return;
    }

    // Check argument count
    if (!sym->isVariadic) {
        if (node.arguments.size() != sym->paramTypes.size()) {
            DiagnosticEngine::instance().error(node.location,
                "function '" + node.callee + "' expects " +
                std::to_string(sym->paramTypes.size()) + " arguments, got " +
                std::to_string(node.arguments.size()));
        }
    } else {
        if (node.arguments.size() < sym->paramTypes.size()) {
            DiagnosticEngine::instance().error(node.location,
                "too few arguments to function '" + node.callee + "'");
        }
    }

    // Type-check each argument
    for (size_t i = 0; i < node.arguments.size(); ++i) {
        node.arguments[i]->accept(*this);

        if (i < sym->paramTypes.size()) {
            TypeSpec argType = lastExprType_;
            if (!isImplicitlyConvertible(argType, sym->paramTypes[i])) {
                DiagnosticEngine::instance().warning(node.location,
                    "implicit conversion from " + argType.toString() +
                    " to " + sym->paramTypes[i].toString() +
                    " in argument " + std::to_string(i + 1));
            }
        }
    }

    node.resolvedType = sym->returnType;
    lastExprType_ = node.resolvedType;
}

void SemanticAnalyzer::visit(AssignExpr& node) {
    auto* sym = symbolTable_.lookup(node.target);
    if (!sym) {
        DiagnosticEngine::instance().error(node.location,
            "assignment to undeclared variable '" + node.target + "'");
        node.resolvedType.base = BaseType::Unknown;
        lastExprType_ = node.resolvedType;
        return;
    }

    if (sym->isConst) {
        DiagnosticEngine::instance().error(node.location,
            "cannot assign to const variable '" + node.target + "'");
    }

    node.value->accept(*this);
    TypeSpec valueType = lastExprType_;

    if (!isImplicitlyConvertible(valueType, sym->type)) {
        DiagnosticEngine::instance().error(node.location,
            "cannot assign " + valueType.toString() + " to " +
            sym->type.toString());
    }

    node.resolvedType = sym->type;
    lastExprType_ = node.resolvedType;
}

// ═══════════════════════════════════════════════════════════════════════════
// Statement Visitors
// ═══════════════════════════════════════════════════════════════════════════

void SemanticAnalyzer::visit(ExprStmt& node) {
    if (node.expression) {
        node.expression->accept(*this);
    }
}

void SemanticAnalyzer::visit(VarDeclStmt& node) {
    if (node.type.base == BaseType::Void) {
        DiagnosticEngine::instance().error(node.location,
            "cannot declare variable of type 'void'");
    }

    if (symbolTable_.lookupLocal(node.name)) {
        DiagnosticEngine::instance().error(node.location,
            "redeclaration of '" + node.name + "' in the same scope");
        return;
    }

    SymbolInfo info;
    info.name = node.name;
    info.type = node.type;
    info.isConst = node.type.isConst;
    info.isInitialized = (node.initializer != nullptr);
    info.declLocation = node.location;

    if (node.initializer) {
        node.initializer->accept(*this);
        TypeSpec initType = lastExprType_;

        if (!isImplicitlyConvertible(initType, node.type)) {
            DiagnosticEngine::instance().error(node.location,
                "cannot initialize variable of type " + node.type.toString() +
                " with value of type " + initType.toString());
        }
    }

    symbolTable_.insert(node.name, info);
}

void SemanticAnalyzer::visit(ReturnStmt& node) {
    auto retType = symbolTable_.currentScope().getEnclosingFunctionReturnType();

    if (!retType.has_value()) {
        DiagnosticEngine::instance().error(node.location,
            "return statement outside of function");
        return;
    }

    if (node.value) {
        node.value->accept(*this);
        TypeSpec valueType = lastExprType_;

        if (retType->base == BaseType::Void) {
            DiagnosticEngine::instance().error(node.location,
                "void function should not return a value");
        } else if (!isImplicitlyConvertible(valueType, *retType)) {
            DiagnosticEngine::instance().error(node.location,
                "return type mismatch: expected " + retType->toString() +
                ", got " + valueType.toString());
        }
    } else if (retType->base != BaseType::Void) {
        DiagnosticEngine::instance().warning(node.location,
            "non-void function should return a value");
    }
}

void SemanticAnalyzer::visit(IfStmt& node) {
    node.condition->accept(*this);
    node.thenBranch->accept(*this);
    if (node.elseBranch) {
        node.elseBranch->accept(*this);
    }
}

void SemanticAnalyzer::visit(WhileStmt& node) {
    node.condition->accept(*this);
    symbolTable_.pushScope(Scope::Kind::Loop);
    node.body->accept(*this);
    symbolTable_.popScope();
}

void SemanticAnalyzer::visit(ForStmt& node) {
    symbolTable_.pushScope(Scope::Kind::Loop);

    if (node.init) node.init->accept(*this);
    if (node.condition) node.condition->accept(*this);
    if (node.increment) node.increment->accept(*this);
    node.body->accept(*this);

    symbolTable_.popScope();
}

void SemanticAnalyzer::visit(BreakStmt& node) {
    if (!symbolTable_.currentScope().isInsideLoop()) {
        DiagnosticEngine::instance().error(node.location,
            "'break' statement not inside a loop");
    }
}

void SemanticAnalyzer::visit(ContinueStmt& node) {
    if (!symbolTable_.currentScope().isInsideLoop()) {
        DiagnosticEngine::instance().error(node.location,
            "'continue' statement not inside a loop");
    }
}

void SemanticAnalyzer::visit(CompoundStmt& node) {
    symbolTable_.pushScope(Scope::Kind::Block);
    for (auto& stmt : node.statements) {
        stmt->accept(*this);
    }
    symbolTable_.popScope();
}

// ═══════════════════════════════════════════════════════════════════════════
// Declaration Visitors
// ═══════════════════════════════════════════════════════════════════════════

void SemanticAnalyzer::visit(FunctionDecl& node) {
    // Register function in current (global) scope
    SymbolInfo funcInfo;
    funcInfo.name = node.name;
    funcInfo.isFunction = true;
    funcInfo.returnType = node.returnType;
    funcInfo.isVariadic = node.isVariadic;
    funcInfo.isInitialized = true;
    funcInfo.declLocation = node.location;

    for (const auto& param : node.params) {
        funcInfo.paramTypes.push_back(param.type);
    }

    if (!symbolTable_.insert(node.name, funcInfo)) {
        // Allow redeclaration if it's a compatible forward declaration
        DiagnosticEngine::instance().warning(node.location,
            "redefinition of function '" + node.name + "'");
    }

    // Enter function scope
    symbolTable_.pushScope(Scope::Kind::Function);
    symbolTable_.currentScope().setFunctionReturnType(node.returnType);

    // Register parameters
    for (const auto& param : node.params) {
        SymbolInfo paramInfo;
        paramInfo.name = param.name;
        paramInfo.type = param.type;
        paramInfo.isParameter = true;
        paramInfo.isInitialized = true;
        paramInfo.declLocation = param.location;

        if (!symbolTable_.insert(param.name, paramInfo)) {
            DiagnosticEngine::instance().error(param.location,
                "duplicate parameter name '" + param.name + "'");
        }
    }

    // Analyze body
    if (node.body) {
        for (auto& stmt : node.body->statements) {
            stmt->accept(*this);
        }
    }

    symbolTable_.popScope();
}

void SemanticAnalyzer::visit(ExternDecl& node) {
    SymbolInfo funcInfo;
    funcInfo.name = node.name;
    funcInfo.isFunction = true;
    funcInfo.returnType = node.returnType;
    funcInfo.isVariadic = node.isVariadic;
    funcInfo.isInitialized = true;
    funcInfo.declLocation = node.location;

    for (const auto& param : node.params) {
        funcInfo.paramTypes.push_back(param.type);
    }

    symbolTable_.insert(node.name, funcInfo);
}

void SemanticAnalyzer::visit(TranslationUnit& node) {
    for (auto& decl : node.declarations) {
        if (decl) decl->accept(*this);
    }
}

// ═══════════════════════════════════════════════════════════════════════════
// Type Helpers
// ═══════════════════════════════════════════════════════════════════════════

TypeSpec SemanticAnalyzer::promoteTypes(const TypeSpec& left,
                                        const TypeSpec& right,
                                        const SourceLocation& loc) {
    TypeSpec result;
    // Promotion: double > float > int > char > bool
    if (left.base == BaseType::Double || right.base == BaseType::Double) {
        result.base = BaseType::Double;
    } else if (left.base == BaseType::Float || right.base == BaseType::Float) {
        result.base = BaseType::Float;
    } else {
        result.base = BaseType::Int;
    }
    return result;
}

bool SemanticAnalyzer::isImplicitlyConvertible(const TypeSpec& from,
                                                const TypeSpec& to) const {
    if (from == to) return true;
    if (from.isNumeric() && to.isNumeric()) return true;
    if (from.base == BaseType::Bool && to.isNumeric()) return true;
    if (from.isNumeric() && to.base == BaseType::Bool) return true;
    // Allow char* / string interop
    if (from.base == BaseType::String && to.base == BaseType::String) return true;
    return false;
}

} // namespace compiler
