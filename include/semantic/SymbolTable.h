#pragma once
/// @file SymbolTable.h
/// @brief Scoped symbol table for semantic analysis.
///
/// Manages nested scopes with a stack-based approach. Each scope contains
/// symbols (variables, functions) with their type information. Supports
/// lookup with scope chain traversal for name resolution.

#include "../parser/AST.h"
#include <string>
#include <unordered_map>
#include <vector>
#include <memory>
#include <optional>

namespace compiler {

/// Information stored for each symbol in the table.
struct SymbolInfo {
    std::string name;
    TypeSpec    type;
    bool        isFunction  = false;
    bool        isConst     = false;
    bool        isInitialized = false;
    bool        isParameter = false;
    SourceLocation declLocation;

    // Function-specific info
    std::vector<TypeSpec> paramTypes;
    TypeSpec              returnType;
    bool                  isVariadic = false;
};

/// A single scope level in the symbol table.
class Scope {
public:
    enum class Kind {
        Global,
        Function,
        Block,
        Loop
    };

    explicit Scope(Kind kind, Scope* parent = nullptr);

    /// Insert a symbol into this scope. Returns false if already declared.
    bool insert(const std::string& name, SymbolInfo info);

    /// Look up a symbol in this scope only (no parent traversal).
    [[nodiscard]] SymbolInfo* lookupLocal(const std::string& name);

    /// Look up a symbol traversing the scope chain upward.
    [[nodiscard]] SymbolInfo* lookup(const std::string& name);

    /// Check if a name exists in this scope only.
    [[nodiscard]] bool existsLocal(const std::string& name) const;

    [[nodiscard]] Kind getKind() const { return kind_; }
    [[nodiscard]] Scope* getParent() const { return parent_; }

    /// Check if we're inside a loop (traverses parent chain).
    [[nodiscard]] bool isInsideLoop() const;

    /// Check if we're inside a function (traverses parent chain).
    [[nodiscard]] bool isInsideFunction() const;

    /// Get the enclosing function's return type.
    [[nodiscard]] std::optional<TypeSpec> getEnclosingFunctionReturnType() const;

    /// Set function return type for function scopes.
    void setFunctionReturnType(TypeSpec type) { functionReturnType_ = std::move(type); }

private:
    Kind                                       kind_;
    Scope*                                     parent_;
    std::unordered_map<std::string, SymbolInfo> symbols_;
    std::optional<TypeSpec>                     functionReturnType_;
};

/// Manages the scope stack for the semantic analyzer.
class SymbolTable {
public:
    SymbolTable();

    /// Push a new scope onto the stack.
    void pushScope(Scope::Kind kind);

    /// Pop the current scope off the stack.
    void popScope();

    /// Insert a symbol into the current scope.
    bool insert(const std::string& name, SymbolInfo info);

    /// Look up a symbol in the current scope chain.
    [[nodiscard]] SymbolInfo* lookup(const std::string& name);

    /// Look up a symbol in the current scope only.
    [[nodiscard]] SymbolInfo* lookupLocal(const std::string& name);

    /// Get the current scope.
    [[nodiscard]] Scope& currentScope();

    /// Check if we're at global scope.
    [[nodiscard]] bool isGlobalScope() const;

private:
    std::vector<std::unique_ptr<Scope>> scopes_;
};

} // namespace compiler
