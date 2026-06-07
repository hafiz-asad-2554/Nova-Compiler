/// @file Parser.cpp
/// @brief Complete recursive descent parser implementation.

#include "parser/Parser.h"
#include "common/Error.h"
#include <iostream>

namespace compiler {

Parser::Parser(Lexer& lexer) : lexer_(lexer) {
    // Prime the parser with the first token
    currentToken_ = lexer_.nextToken();
}

// ═══════════════════════════════════════════════════════════════════════════
// Token Management
// ═══════════════════════════════════════════════════════════════════════════

Token Parser::advance() {
    previousToken_ = currentToken_;
    currentToken_ = lexer_.nextToken();
    return previousToken_;
}

const Token& Parser::current() const {
    return currentToken_;
}

const Token& Parser::peek() {
    return lexer_.peekToken();
}

bool Parser::check(TokenKind kind) {
    return currentToken_.kind == kind;
}

bool Parser::match(TokenKind kind) {
    if (check(kind)) {
        advance();
        return true;
    }
    return false;
}

Token Parser::expect(TokenKind kind, const std::string& errorMsg) {
    if (check(kind)) {
        return advance();
    }
    DiagnosticEngine::instance().error(currentToken_.location, errorMsg +
        " (got '" + currentToken_.lexeme + "')");
    hadError_ = true;
    panicMode_ = true;
    return currentToken_; // Return current token, don't advance
}

void Parser::synchronize() {
    panicMode_ = false;
    while (!check(TokenKind::Eof)) {
        // If previous token was a semicolon, we're at a statement boundary
        if (previousToken_.kind == TokenKind::Semicolon) return;

        switch (currentToken_.kind) {
            case TokenKind::Kw_int:
            case TokenKind::Kw_float:
            case TokenKind::Kw_double:
            case TokenKind::Kw_char:
            case TokenKind::Kw_bool:
            case TokenKind::Kw_void:
            case TokenKind::Kw_string:
            case TokenKind::Kw_if:
            case TokenKind::Kw_while:
            case TokenKind::Kw_for:
            case TokenKind::Kw_return:
            case TokenKind::Kw_extern:
            case TokenKind::RightBrace:
                return;
            default:
                advance();
        }
    }
}

// ═══════════════════════════════════════════════════════════════════════════
// Type Parsing
// ═══════════════════════════════════════════════════════════════════════════

bool Parser::isTypeKeyword(TokenKind kind) const {
    return kind == TokenKind::Kw_int    || kind == TokenKind::Kw_float  ||
           kind == TokenKind::Kw_double || kind == TokenKind::Kw_char   ||
           kind == TokenKind::Kw_bool   || kind == TokenKind::Kw_void   ||
           kind == TokenKind::Kw_string;
}

TypeSpec Parser::parseTypeSpec() {
    TypeSpec type;

    // Handle 'const' qualifier
    if (match(TokenKind::Kw_const)) {
        type.isConst = true;
    }

    // Base type
    Token typeTok = advance();
    switch (typeTok.kind) {
        case TokenKind::Kw_int:    type.base = BaseType::Int;    break;
        case TokenKind::Kw_float:  type.base = BaseType::Float;  break;
        case TokenKind::Kw_double: type.base = BaseType::Double; break;
        case TokenKind::Kw_char:   type.base = BaseType::Char;   break;
        case TokenKind::Kw_bool:   type.base = BaseType::Bool;   break;
        case TokenKind::Kw_void:   type.base = BaseType::Void;   break;
        case TokenKind::Kw_string: type.base = BaseType::String; break;
        default:
            DiagnosticEngine::instance().error(typeTok.location,
                "expected type specifier, got '" + typeTok.lexeme + "'");
            type.base = BaseType::Unknown;
    }

    // Handle pointer
    if (match(TokenKind::Star)) {
        type.isPointer = true;
    }

    return type;
}

// ═══════════════════════════════════════════════════════════════════════════
// Top-Level Parsing
// ═══════════════════════════════════════════════════════════════════════════

std::unique_ptr<TranslationUnit> Parser::parseTranslationUnit() {
    auto unit = std::make_unique<TranslationUnit>(currentToken_.location);

    while (!check(TokenKind::Eof)) {
        // Skip preprocessor directives
        if (check(TokenKind::Kw_include) || check(TokenKind::Kw_define) ||
            check(TokenKind::Hash)) {
            advance();
            continue;
        }

        auto decl = parseDeclaration();
        if (decl) {
            unit->declarations.push_back(std::move(decl));
        }

        if (panicMode_) {
            synchronize();
        }
    }

    return unit;
}

ASTNodePtr Parser::parseDeclaration() {
    // Handle 'extern' declarations
    if (check(TokenKind::Kw_extern)) {
        return parseExternDecl();
    }

    // Handle 'using namespace std;' — skip it
    if (check(TokenKind::Kw_using)) {
        while (!check(TokenKind::Semicolon) && !check(TokenKind::Eof)) {
            advance();
        }
        if (check(TokenKind::Semicolon)) advance();
        return nullptr;
    }

    // Must be a type-prefixed declaration (function or global variable)
    if (!isTypeKeyword(currentToken_.kind) && !check(TokenKind::Kw_const)) {
        DiagnosticEngine::instance().error(currentToken_.location,
            "expected declaration at top level, got '" + currentToken_.lexeme + "'");
        advance();
        return nullptr;
    }

    TypeSpec type = parseTypeSpec();

    if (!check(TokenKind::Identifier)) {
        DiagnosticEngine::instance().error(currentToken_.location,
            "expected identifier after type specifier");
        return nullptr;
    }

    std::string name = advance().lexeme;

    // If followed by '(', it's a function declaration
    if (check(TokenKind::LeftParen)) {
        return parseFunctionDecl(type, name);
    }

    // Otherwise, it's a global variable declaration
    // Parse as a variable declaration statement
    auto stmt = parseVarDeclStmt(type, name);
    // Wrap in a function-level construct or handle as global
    // For simplicity, we wrap global vars in a special node
    return stmt;
}

std::unique_ptr<FunctionDecl> Parser::parseFunctionDecl(
    TypeSpec returnType, const std::string& name)
{
    auto loc = previousToken_.location;

    expect(TokenKind::LeftParen, "expected '(' after function name");

    bool isVariadic = false;
    auto params = parseParameterList(isVariadic);

    expect(TokenKind::RightParen, "expected ')' after parameter list");

    // Function body
    auto body = parseCompoundStmt();

    auto funcDecl = std::make_unique<FunctionDecl>(
        returnType, name, std::move(params), std::move(body), loc);
    funcDecl->isVariadic = isVariadic;
    return funcDecl;
}

std::unique_ptr<ExternDecl> Parser::parseExternDecl() {
    auto loc = currentToken_.location;
    advance(); // consume 'extern'

    // Skip optional "C" string
    if (check(TokenKind::StringLiteral)) {
        advance();
    }

    TypeSpec retType = parseTypeSpec();

    std::string name = expect(TokenKind::Identifier,
        "expected function name in extern declaration").lexeme;

    expect(TokenKind::LeftParen, "expected '(' in extern declaration");

    bool isVariadic = false;
    auto params = parseParameterList(isVariadic);

    expect(TokenKind::RightParen, "expected ')' in extern declaration");
    expect(TokenKind::Semicolon, "expected ';' after extern declaration");

    return std::make_unique<ExternDecl>(
        retType, name, std::move(params), isVariadic, loc);
}

std::vector<ParamDecl> Parser::parseParameterList(bool& isVariadic) {
    std::vector<ParamDecl> params;
    isVariadic = false;

    if (check(TokenKind::RightParen)) {
        return params;
    }

    // Handle 'void' as sole parameter
    if (check(TokenKind::Kw_void) && peek().kind == TokenKind::RightParen) {
        advance();
        return params;
    }

    do {
        // Check for variadic '...'
        if (check(TokenKind::Dot)) {
            advance(); advance(); advance(); // consume '...'
            isVariadic = true;
            break;
        }

        ParamDecl param;
        param.location = currentToken_.location;
        param.type = parseTypeSpec();

        if (check(TokenKind::Identifier)) {
            param.name = advance().lexeme;
        }

        params.push_back(std::move(param));
    } while (match(TokenKind::Comma));

    return params;
}

// ═══════════════════════════════════════════════════════════════════════════
// Statement Parsing
// ═══════════════════════════════════════════════════════════════════════════

StmtPtr Parser::parseStatement() {
    if (check(TokenKind::LeftBrace))   return parseCompoundStmt();
    if (check(TokenKind::Kw_if))       return parseIfStmt();
    if (check(TokenKind::Kw_while))    return parseWhileStmt();
    if (check(TokenKind::Kw_for))      return parseForStmt();
    if (check(TokenKind::Kw_return))   return parseReturnStmt();
    if (check(TokenKind::Kw_break))    return parseBreakStmt();
    if (check(TokenKind::Kw_continue)) return parseContinueStmt();

    // Check for variable declaration (type keyword followed by identifier)
    if (isTypeKeyword(currentToken_.kind) || check(TokenKind::Kw_const)) {
        TypeSpec type = parseTypeSpec();
        std::string name = expect(TokenKind::Identifier,
            "expected variable name").lexeme;
        return parseVarDeclStmt(type, name);
    }

    return parseExpressionStmt();
}

std::unique_ptr<CompoundStmt> Parser::parseCompoundStmt() {
    auto loc = currentToken_.location;
    expect(TokenKind::LeftBrace, "expected '{'");

    std::vector<StmtPtr> stmts;
    while (!check(TokenKind::RightBrace) && !check(TokenKind::Eof)) {
        auto stmt = parseStatement();
        if (stmt) {
            stmts.push_back(std::move(stmt));
        }
        if (panicMode_) synchronize();
    }

    expect(TokenKind::RightBrace, "expected '}'");
    return std::make_unique<CompoundStmt>(std::move(stmts), loc);
}

StmtPtr Parser::parseVarDeclStmt(TypeSpec type, const std::string& name) {
    auto loc = previousToken_.location;
    ExprPtr init = nullptr;

    if (match(TokenKind::Assign)) {
        init = parseExpression();
    }

    expect(TokenKind::Semicolon, "expected ';' after variable declaration");
    return std::make_unique<VarDeclStmt>(type, name, std::move(init), loc);
}

StmtPtr Parser::parseIfStmt() {
    auto loc = currentToken_.location;
    advance(); // consume 'if'

    expect(TokenKind::LeftParen, "expected '(' after 'if'");
    auto condition = parseExpression();
    expect(TokenKind::RightParen, "expected ')' after if condition");

    auto thenBranch = parseStatement();

    StmtPtr elseBranch = nullptr;
    if (match(TokenKind::Kw_else)) {
        elseBranch = parseStatement();
    }

    return std::make_unique<IfStmt>(
        std::move(condition), std::move(thenBranch),
        std::move(elseBranch), loc);
}

StmtPtr Parser::parseWhileStmt() {
    auto loc = currentToken_.location;
    advance(); // consume 'while'

    expect(TokenKind::LeftParen, "expected '(' after 'while'");
    auto condition = parseExpression();
    expect(TokenKind::RightParen, "expected ')' after while condition");

    auto body = parseStatement();

    return std::make_unique<WhileStmt>(
        std::move(condition), std::move(body), loc);
}

StmtPtr Parser::parseForStmt() {
    auto loc = currentToken_.location;
    advance(); // consume 'for'

    expect(TokenKind::LeftParen, "expected '(' after 'for'");

    // Init
    StmtPtr init = nullptr;
    if (!check(TokenKind::Semicolon)) {
        if (isTypeKeyword(currentToken_.kind) || check(TokenKind::Kw_const)) {
            TypeSpec type = parseTypeSpec();
            std::string name = expect(TokenKind::Identifier,
                "expected variable name in for-init").lexeme;
            init = parseVarDeclStmt(type, name);
        } else {
            init = parseExpressionStmt();
        }
    } else {
        advance(); // consume ';'
    }

    // Condition
    ExprPtr condition = nullptr;
    if (!check(TokenKind::Semicolon)) {
        condition = parseExpression();
    }
    expect(TokenKind::Semicolon, "expected ';' after for condition");

    // Increment
    ExprPtr increment = nullptr;
    if (!check(TokenKind::RightParen)) {
        increment = parseExpression();
    }
    expect(TokenKind::RightParen, "expected ')' after for clauses");

    auto body = parseStatement();

    return std::make_unique<ForStmt>(
        std::move(init), std::move(condition),
        std::move(increment), std::move(body), loc);
}

StmtPtr Parser::parseReturnStmt() {
    auto loc = currentToken_.location;
    advance(); // consume 'return'

    ExprPtr value = nullptr;
    if (!check(TokenKind::Semicolon)) {
        value = parseExpression();
    }

    expect(TokenKind::Semicolon, "expected ';' after return");
    return std::make_unique<ReturnStmt>(std::move(value), loc);
}

StmtPtr Parser::parseBreakStmt() {
    auto loc = currentToken_.location;
    advance();
    expect(TokenKind::Semicolon, "expected ';' after break");
    return std::make_unique<BreakStmt>(loc);
}

StmtPtr Parser::parseContinueStmt() {
    auto loc = currentToken_.location;
    advance();
    expect(TokenKind::Semicolon, "expected ';' after continue");
    return std::make_unique<ContinueStmt>(loc);
}

StmtPtr Parser::parseExpressionStmt() {
    auto loc = currentToken_.location;
    auto expr = parseExpression();
    expect(TokenKind::Semicolon, "expected ';' after expression");
    return std::make_unique<ExprStmt>(std::move(expr), loc);
}

// ═══════════════════════════════════════════════════════════════════════════
// Expression Parsing (Precedence Climbing)
// ═══════════════════════════════════════════════════════════════════════════

ExprPtr Parser::parseExpression() {
    return parseAssignment();
}

ExprPtr Parser::parseAssignment() {
    auto expr = parseLogicalOr();

    if (check(TokenKind::Assign)) {
        auto loc = currentToken_.location;
        advance();

        // LHS must be an identifier
        auto* ident = dynamic_cast<IdentifierExpr*>(expr.get());
        if (!ident) {
            DiagnosticEngine::instance().error(loc,
                "left-hand side of assignment must be a variable");
            return expr;
        }

        auto value = parseAssignment(); // Right-associative
        return std::make_unique<AssignExpr>(
            ident->name, std::move(value), loc);
    }

    // Compound assignment operators
    if (check(TokenKind::PlusAssign) || check(TokenKind::MinusAssign) ||
        check(TokenKind::StarAssign) || check(TokenKind::SlashAssign) ||
        check(TokenKind::PercentAssign)) {
        auto loc = currentToken_.location;
        auto opTok = advance();

        auto* ident = dynamic_cast<IdentifierExpr*>(expr.get());
        if (!ident) {
            DiagnosticEngine::instance().error(loc,
                "left-hand side of compound assignment must be a variable");
            return expr;
        }

        BinaryOp op;
        switch (opTok.kind) {
            case TokenKind::PlusAssign:    op = BinaryOp::Add; break;
            case TokenKind::MinusAssign:   op = BinaryOp::Sub; break;
            case TokenKind::StarAssign:    op = BinaryOp::Mul; break;
            case TokenKind::SlashAssign:   op = BinaryOp::Div; break;
            case TokenKind::PercentAssign: op = BinaryOp::Mod; break;
            default: op = BinaryOp::Add; // unreachable
        }

        auto rhs = parseAssignment();
        auto lhsCopy = std::make_unique<IdentifierExpr>(ident->name, ident->location);
        auto binExpr = std::make_unique<BinaryExpr>(
            op, std::move(lhsCopy), std::move(rhs), loc);
        return std::make_unique<AssignExpr>(
            ident->name, std::move(binExpr), loc);
    }

    return expr;
}

ExprPtr Parser::parseLogicalOr() {
    auto left = parseLogicalAnd();

    while (check(TokenKind::LogicalOr)) {
        auto loc = currentToken_.location;
        advance();
        auto right = parseLogicalAnd();
        left = std::make_unique<BinaryExpr>(
            BinaryOp::LogicalOr, std::move(left), std::move(right), loc);
    }

    return left;
}

ExprPtr Parser::parseLogicalAnd() {
    auto left = parseBitwiseOr();

    while (check(TokenKind::LogicalAnd)) {
        auto loc = currentToken_.location;
        advance();
        auto right = parseBitwiseOr();
        left = std::make_unique<BinaryExpr>(
            BinaryOp::LogicalAnd, std::move(left), std::move(right), loc);
    }

    return left;
}

ExprPtr Parser::parseBitwiseOr() {
    auto left = parseBitwiseXor();

    while (check(TokenKind::BitwiseOr)) {
        auto loc = currentToken_.location;
        advance();
        auto right = parseBitwiseXor();
        left = std::make_unique<BinaryExpr>(
            BinaryOp::BitwiseOr, std::move(left), std::move(right), loc);
    }

    return left;
}

ExprPtr Parser::parseBitwiseXor() {
    auto left = parseBitwiseAnd();

    while (check(TokenKind::BitwiseXor)) {
        auto loc = currentToken_.location;
        advance();
        auto right = parseBitwiseAnd();
        left = std::make_unique<BinaryExpr>(
            BinaryOp::BitwiseXor, std::move(left), std::move(right), loc);
    }

    return left;
}

ExprPtr Parser::parseBitwiseAnd() {
    auto left = parseEquality();

    while (check(TokenKind::BitwiseAnd)) {
        auto loc = currentToken_.location;
        advance();
        auto right = parseEquality();
        left = std::make_unique<BinaryExpr>(
            BinaryOp::BitwiseAnd, std::move(left), std::move(right), loc);
    }

    return left;
}

ExprPtr Parser::parseEquality() {
    auto left = parseComparison();

    while (check(TokenKind::EqualEqual) || check(TokenKind::NotEqual)) {
        auto loc = currentToken_.location;
        BinaryOp op = (advance().kind == TokenKind::EqualEqual)
            ? BinaryOp::Equal : BinaryOp::NotEqual;
        auto right = parseComparison();
        left = std::make_unique<BinaryExpr>(
            op, std::move(left), std::move(right), loc);
    }

    return left;
}

ExprPtr Parser::parseComparison() {
    auto left = parseShift();

    while (check(TokenKind::Less) || check(TokenKind::Greater) ||
           check(TokenKind::LessEqual) || check(TokenKind::GreaterEqual)) {
        auto loc = currentToken_.location;
        auto tok = advance();
        BinaryOp op;
        switch (tok.kind) {
            case TokenKind::Less:         op = BinaryOp::Less; break;
            case TokenKind::Greater:      op = BinaryOp::Greater; break;
            case TokenKind::LessEqual:    op = BinaryOp::LessEqual; break;
            case TokenKind::GreaterEqual: op = BinaryOp::GreaterEqual; break;
            default: op = BinaryOp::Less; // unreachable
        }
        auto right = parseShift();
        left = std::make_unique<BinaryExpr>(
            op, std::move(left), std::move(right), loc);
    }

    return left;
}

ExprPtr Parser::parseShift() {
    auto left = parseAddition();

    while (check(TokenKind::ShiftLeft) || check(TokenKind::ShiftRight)) {
        auto loc = currentToken_.location;
        BinaryOp op = (advance().kind == TokenKind::ShiftLeft)
            ? BinaryOp::ShiftLeft : BinaryOp::ShiftRight;
        auto right = parseAddition();
        left = std::make_unique<BinaryExpr>(
            op, std::move(left), std::move(right), loc);
    }

    return left;
}

ExprPtr Parser::parseAddition() {
    auto left = parseMultiplication();

    while (check(TokenKind::Plus) || check(TokenKind::Minus)) {
        auto loc = currentToken_.location;
        BinaryOp op = (advance().kind == TokenKind::Plus)
            ? BinaryOp::Add : BinaryOp::Sub;
        auto right = parseMultiplication();
        left = std::make_unique<BinaryExpr>(
            op, std::move(left), std::move(right), loc);
    }

    return left;
}

ExprPtr Parser::parseMultiplication() {
    auto left = parseUnary();

    while (check(TokenKind::Star) || check(TokenKind::Slash) ||
           check(TokenKind::Percent)) {
        auto loc = currentToken_.location;
        auto tok = advance();
        BinaryOp op;
        switch (tok.kind) {
            case TokenKind::Star:    op = BinaryOp::Mul; break;
            case TokenKind::Slash:   op = BinaryOp::Div; break;
            case TokenKind::Percent: op = BinaryOp::Mod; break;
            default: op = BinaryOp::Mul; // unreachable
        }
        auto right = parseUnary();
        left = std::make_unique<BinaryExpr>(
            op, std::move(left), std::move(right), loc);
    }

    return left;
}

ExprPtr Parser::parseUnary() {
    if (check(TokenKind::Minus)) {
        auto loc = currentToken_.location;
        advance();
        auto operand = parseUnary();
        return std::make_unique<UnaryExpr>(
            UnaryOp::Negate, std::move(operand), loc);
    }

    if (check(TokenKind::LogicalNot)) {
        auto loc = currentToken_.location;
        advance();
        auto operand = parseUnary();
        return std::make_unique<UnaryExpr>(
            UnaryOp::LogicalNot, std::move(operand), loc);
    }

    if (check(TokenKind::BitwiseNot)) {
        auto loc = currentToken_.location;
        advance();
        auto operand = parseUnary();
        return std::make_unique<UnaryExpr>(
            UnaryOp::BitwiseNot, std::move(operand), loc);
    }

    if (check(TokenKind::PlusPlus)) {
        auto loc = currentToken_.location;
        advance();
        auto operand = parseUnary();
        return std::make_unique<UnaryExpr>(
            UnaryOp::PreInc, std::move(operand), loc);
    }

    if (check(TokenKind::MinusMinus)) {
        auto loc = currentToken_.location;
        advance();
        auto operand = parseUnary();
        return std::make_unique<UnaryExpr>(
            UnaryOp::PreDec, std::move(operand), loc);
    }

    return parsePostfix();
}

ExprPtr Parser::parsePostfix() {
    auto expr = parsePrimary();

    while (true) {
        if (check(TokenKind::PlusPlus)) {
            auto loc = currentToken_.location;
            advance();
            expr = std::make_unique<UnaryExpr>(
                UnaryOp::PostInc, std::move(expr), loc);
        } else if (check(TokenKind::MinusMinus)) {
            auto loc = currentToken_.location;
            advance();
            expr = std::make_unique<UnaryExpr>(
                UnaryOp::PostDec, std::move(expr), loc);
        } else {
            break;
        }
    }

    return expr;
}

ExprPtr Parser::parsePrimary() {
    auto loc = currentToken_.location;

    // Integer literal
    if (check(TokenKind::IntLiteral)) {
        auto tok = advance();
        return std::make_unique<IntLiteralExpr>(tok.intValue, loc);
    }

    // Float literal
    if (check(TokenKind::FloatLiteral)) {
        auto tok = advance();
        return std::make_unique<FloatLiteralExpr>(tok.floatValue, loc);
    }

    // Boolean literal
    if (check(TokenKind::BoolLiteral) ||
        check(TokenKind::Kw_true) || check(TokenKind::Kw_false)) {
        auto tok = advance();
        bool val = (tok.lexeme == "true" || tok.intValue != 0);
        return std::make_unique<BoolLiteralExpr>(val, loc);
    }

    // Character literal
    if (check(TokenKind::CharLiteral)) {
        auto tok = advance();
        return std::make_unique<CharLiteralExpr>(tok.charValue, loc);
    }

    // String literal
    if (check(TokenKind::StringLiteral)) {
        auto tok = advance();
        return std::make_unique<StringLiteralExpr>(tok.lexeme, loc);
    }

    // nullptr
    if (check(TokenKind::Kw_nullptr)) {
        advance();
        return std::make_unique<NullptrLiteralExpr>(loc);
    }

    // Identifier or function call
    if (check(TokenKind::Identifier)) {
        auto tok = advance();
        std::string name = tok.lexeme;

        // Check for function call
        if (check(TokenKind::LeftParen)) {
            advance(); // consume '('
            std::vector<ExprPtr> args;

            if (!check(TokenKind::RightParen)) {
                do {
                    args.push_back(parseExpression());
                } while (match(TokenKind::Comma));
            }

            expect(TokenKind::RightParen, "expected ')' after arguments");
            return std::make_unique<CallExpr>(
                name, std::move(args), loc);
        }

        return std::make_unique<IdentifierExpr>(name, loc);
    }

    // Parenthesized expression
    if (check(TokenKind::LeftParen)) {
        advance();
        auto expr = parseExpression();
        expect(TokenKind::RightParen, "expected ')'");
        return expr;
    }

    DiagnosticEngine::instance().error(loc,
        "expected expression, got '" + currentToken_.lexeme + "'");
    hadError_ = true;
    panicMode_ = true;
    advance();
    return std::make_unique<IntLiteralExpr>(0, loc); // Error recovery placeholder
}

} // namespace compiler
