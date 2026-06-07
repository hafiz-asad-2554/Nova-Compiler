#pragma once
/// @file CodeGen.h
/// @brief LLVM IR code generator using the Visitor pattern.

#include "../parser/AST.h"
#include "../common/Error.h"

#include <llvm/IR/IRBuilder.h>
#include <llvm/IR/LLVMContext.h>
#include <llvm/IR/Module.h>
#include <llvm/IR/Value.h>
#include <llvm/IR/Verifier.h>
#include <llvm/IR/LegacyPassManager.h>
#include <llvm/Target/TargetMachine.h>
#include <llvm/Target/TargetOptions.h>
#include <llvm/TargetParser/Host.h>
#include <llvm/MC/TargetRegistry.h>
#include <llvm/Support/TargetSelect.h>
#include <llvm/Support/FileSystem.h>
#include <llvm/Support/raw_ostream.h>
#include <llvm/Transforms/InstCombine/InstCombine.h>
#include <llvm/Transforms/Scalar.h>
#include <llvm/Transforms/Scalar/GVN.h>
#include <llvm/Passes/PassBuilder.h>

#include <string>
#include <unordered_map>
#include <stack>
#include <memory>

namespace compiler {

class CodeGenerator : public ASTVisitor {
public:
    CodeGenerator(const std::string& moduleName,
                  const std::string& targetTriple = "");
    ~CodeGenerator() = default;

    /// Generate LLVM IR for the entire translation unit.
    bool generate(TranslationUnit& unit);

    /// Emit LLVM IR to a file (.ll).
    bool emitIR(const std::string& filename);

    /// Emit object code to a file (.o / .obj).
    bool emitObjectCode(const std::string& filename);

    /// Emit native executable.
    bool emitExecutable(const std::string& objFile,
                        const std::string& outputFile);

    /// Run LLVM optimization passes.
    void optimize(int level = 2);

    /// Get the LLVM module (for inspection/testing).
    llvm::Module& getModule() { return *module_; }

    // ── Visitor implementation ──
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
    /// Convert our TypeSpec to an LLVM type.
    llvm::Type* toLLVMType(const TypeSpec& type);

    /// Get or create a named variable's alloca.
    llvm::AllocaInst* getOrCreateAlloca(const std::string& name);

    /// Create an alloca at the entry of the current function.
    llvm::AllocaInst* createEntryBlockAlloca(llvm::Function* fn,
                                              const std::string& name,
                                              llvm::Type* type);

    /// Declare external C functions (printf, etc.).
    void declareExternals();

    // ── LLVM infrastructure ──
    std::unique_ptr<llvm::LLVMContext> context_;
    std::unique_ptr<llvm::Module>      module_;
    std::unique_ptr<llvm::IRBuilder<>> builder_;
    llvm::TargetMachine*               targetMachine_ = nullptr;

    // ── Code generation state ──
    llvm::Value*   lastValue_ = nullptr;   // Result of last expression visit
    llvm::Function* currentFunction_ = nullptr;

    // Variable name → alloca instruction mapping (per function)
    std::unordered_map<std::string, llvm::AllocaInst*> namedValues_;

    // Loop break/continue targets
    struct LoopContext {
        llvm::BasicBlock* breakBlock    = nullptr;
        llvm::BasicBlock* continueBlock = nullptr;
    };
    std::stack<LoopContext> loopStack_;
};

} // namespace compiler
