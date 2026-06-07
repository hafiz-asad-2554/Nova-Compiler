/// @file SymbolTable.cpp
/// @brief Scoped symbol table implementation.

#include "semantic/SymbolTable.h"

namespace compiler {

// ═══════════════════════════════════════════════════════════════════════════
// Scope Implementation
// ═══════════════════════════════════════════════════════════════════════════

Scope::Scope(Kind kind, Scope* parent)
    : kind_(kind), parent_(parent) {}

bool Scope::insert(const std::string& name, SymbolInfo info) {
    if (existsLocal(name)) {
        return false; // Already declared in this scope
    }
    symbols_[name] = std::move(info);
    return true;
}

SymbolInfo* Scope::lookupLocal(const std::string& name) {
    auto it = symbols_.find(name);
    if (it != symbols_.end()) {
        return &it->second;
    }
    return nullptr;
}

SymbolInfo* Scope::lookup(const std::string& name) {
    // Search in this scope first
    auto* sym = lookupLocal(name);
    if (sym) return sym;

    // Traverse up the scope chain
    if (parent_) {
        return parent_->lookup(name);
    }

    return nullptr;
}

bool Scope::existsLocal(const std::string& name) const {
    return symbols_.find(name) != symbols_.end();
}

bool Scope::isInsideLoop() const {
    if (kind_ == Kind::Loop) return true;
    if (parent_) return parent_->isInsideLoop();
    return false;
}

bool Scope::isInsideFunction() const {
    if (kind_ == Kind::Function) return true;
    if (parent_) return parent_->isInsideFunction();
    return false;
}

std::optional<TypeSpec> Scope::getEnclosingFunctionReturnType() const {
    if (kind_ == Kind::Function && functionReturnType_.has_value()) {
        return functionReturnType_;
    }
    if (parent_) return parent_->getEnclosingFunctionReturnType();
    return std::nullopt;
}

// ═══════════════════════════════════════════════════════════════════════════
// SymbolTable Implementation
// ═══════════════════════════════════════════════════════════════════════════

SymbolTable::SymbolTable() {
    // Start with global scope
    scopes_.push_back(std::make_unique<Scope>(Scope::Kind::Global));
}

void SymbolTable::pushScope(Scope::Kind kind) {
    Scope* parent = scopes_.empty() ? nullptr : scopes_.back().get();
    scopes_.push_back(std::make_unique<Scope>(kind, parent));
}

void SymbolTable::popScope() {
    if (scopes_.size() > 1) {
        scopes_.pop_back();
    }
}

bool SymbolTable::insert(const std::string& name, SymbolInfo info) {
    return scopes_.back()->insert(name, std::move(info));
}

SymbolInfo* SymbolTable::lookup(const std::string& name) {
    return scopes_.back()->lookup(name);
}

SymbolInfo* SymbolTable::lookupLocal(const std::string& name) {
    return scopes_.back()->lookupLocal(name);
}

Scope& SymbolTable::currentScope() {
    return *scopes_.back();
}

bool SymbolTable::isGlobalScope() const {
    return scopes_.size() == 1;
}

} // namespace compiler
