/// @file CodeGen.cpp
/// @brief Code generator implementation emitting LLVM IR and binary code.

#include "codegen/CodeGen.h"
#include <llvm/Support/Host.h>
#include <llvm/Support/TargetSelect.h>
#include <llvm/Target/TargetMachine.h>
#include <llvm/Target/TargetOptions.h>
#include <llvm/MC/TargetRegistry.h>
#include <llvm/IR/LegacyPassManager.h>
#include <llvm/Support/FileSystem.h>
#include <llvm/Support/raw_ostream.h>
#include <llvm/TargetParser/Host.h>

#include <iostream>

namespace compiler {

CodeGenerator::CodeGenerator(const std::string& moduleName, const std::string& targetTriple) {
    context_ = std::make_unique<llvm::LLVMContext>();
    module_ = std::make_unique<llvm::Module>(moduleName, *context_);
    builder_ = std::make_unique<llvm::IRBuilder<>>(*context_);

    // Initialize targets for code generation
    llvm::InitializeAllTargetInfos();
    llvm::InitializeAllTargets();
    llvm::InitializeAllTargetMCs();
    llvm::InitializeAllAsmParsers();
    llvm::InitializeAllAsmPrinters();

    std::string triple = targetTriple;
    if (triple.empty()) {
        triple = llvm::sys::getDefaultTargetTriple();
    }
    module_->setTargetTriple(triple);

    std::string error;
    const llvm::Target* target = llvm::TargetRegistry::lookupTarget(triple, error);
    if (!target) {
        std::cerr << "LLVM Target lookup error: " << error << "\n";
        return;
    }

    std::string cpu = "generic";
    std::string features = "";
    llvm::TargetOptions opt;
    llvm::Reloc::Model relocModel = llvm::Reloc::PIC_;
    targetMachine_ = target->createTargetMachine(triple, cpu, features, opt, relocModel);
    
    if (targetMachine_) {
        module_->setDataLayout(targetMachine_->createDataLayout());
    }
}

llvm::Type* CodeGenerator::toLLVMType(const TypeSpec& type) {
    if (type.isPointer) {
        llvm::Type* base = toLLVMType({type.base, type.isConst, false, false, 0});
        return llvm::PointerType::getUnqual(*context_);
    }

    switch (type.base) {
        case BaseType::Int:     return llvm::Type::getInt32Ty(*context_);
        case BaseType::Float:   return llvm::Type::getFloatTy(*context_);
        case BaseType::Double:  return llvm::Type::getDoubleTy(*context_);
        case BaseType::Char:    return llvm::Type::getInt8Ty(*context_);
        case BaseType::Bool:    return llvm::Type::getInt1Ty(*context_);
        case BaseType::Void:    return llvm::Type::getVoidTy(*context_);
        case BaseType::String:  return llvm::PointerType::getUnqual(*context_); // char*
        default:                return llvm::Type::getVoidTy(*context_);
    }
}

llvm::AllocaInst* CodeGenerator::createEntryBlockAlloca(llvm::Function* fn,
                                                        const std::string& name,
                                                        llvm::Type* type) {
    llvm::IRBuilder<> tmpBuilder(&fn->getEntryBlock(), fn->getEntryBlock().begin());
    return tmpBuilder.CreateAlloca(type, nullptr, name);
}

llvm::AllocaInst* CodeGenerator::getOrCreateAlloca(const std::string& name) {
    auto it = namedValues_.find(name);
    if (it != namedValues_.end()) {
        return it->second;
    }
    return nullptr;
}

bool CodeGenerator::generate(TranslationUnit& unit) {
    unit.accept(*this);
    return !llvm::verifyModule(*module_, &llvm::errs());
}

bool CodeGenerator::emitIR(const std::string& filename) {
    std::error_code ec;
    llvm::raw_fd_ostream os(filename, ec, llvm::sys::fs::OF_None);
    if (ec) {
        std::cerr << "Could not open file: " << ec.message() << "\n";
        return false;
    }
    module_->print(os, nullptr);
    return true;
}

bool CodeGenerator::emitObjectCode(const std::string& filename) {
    if (!targetMachine_) {
        std::cerr << "Target machine not initialized.\n";
        return false;
    }

    std::error_code ec;
    llvm::raw_fd_ostream dest(filename, ec, llvm::sys::fs::OF_None);
    if (ec) {
        std::cerr << "Could not open file: " << ec.message() << "\n";
        return false;
    }

    llvm::legacy::PassManager pass;
    auto fileType = llvm::CodeGenFileType::ObjectFile;

    if (targetMachine_->addPassesToEmitFile(pass, dest, nullptr, fileType)) {
        std::cerr << "TargetMachine can't emit a file of this type\n";
        return false;
    }

    pass.run(*module_);
    dest.flush();
    return true;
}

void CodeGenerator::optimize(int level) {
    if (level == 0) return;

    llvm::LoopAnalysisManager lam;
    llvm::FunctionAnalysisManager fam;
    llvm::CGSCCAnalysisManager cgam;
    llvm::ModuleAnalysisManager mam;

    llvm::PassBuilder pb(targetMachine_);

    pb.registerModuleAnalyses(mam);
    pb.registerCGSCCAnalyses(cgam);
    pb.registerFunctionAnalyses(fam);
    pb.registerLoopAnalyses(lam);
    pb.crossRegisterProxies(lam, fam, cgam, mam);

    llvm::OptimizationLevel optLevel;
    switch (level) {
        case 1:  optLevel = llvm::OptimizationLevel::O1; break;
        case 2:  optLevel = llvm::OptimizationLevel::O2; break;
        case 3:  optLevel = llvm::OptimizationLevel::O3; break;
        default: optLevel = llvm::OptimizationLevel::O2; break;
    }

    llvm::ModulePassManager mpm = pb.buildPerModuleDefaultPipeline(optLevel);
    mpm.run(*module_, mam);
}

// ═══════════════════════════════════════════════════════════════════════════
// AST Node Visitors (CodeGen)
// ═══════════════════════════════════════════════════════════════════════════

void CodeGenerator::visit(IntLiteralExpr& node) {
    lastValue_ = llvm::ConstantInt::get(*context_, llvm::APInt(32, node.value, true));
}

void CodeGenerator::visit(FloatLiteralExpr& node) {
    lastValue_ = llvm::ConstantFP::get(*context_, llvm::APFloat(node.value));
}

void CodeGenerator::visit(BoolLiteralExpr& node) {
    lastValue_ = llvm::ConstantInt::get(*context_, llvm::APInt(1, node.value ? 1 : 0));
}

void CodeGenerator::visit(CharLiteralExpr& node) {
    lastValue_ = llvm::ConstantInt::get(*context_, llvm::APInt(8, node.value));
}

void CodeGenerator::visit(StringLiteralExpr& node) {
    lastValue_ = builder_->CreateGlobalStringPtr(node.value);
}

void CodeGenerator::visit(NullptrLiteralExpr& node) {
    lastValue_ = llvm::ConstantPointerNull::get(llvm::PointerType::getUnqual(*context_));
}

void CodeGenerator::visit(IdentifierExpr& node) {
    llvm::AllocaInst* alloca = getOrCreateAlloca(node.name);
    if (!alloca) {
        // Might be a global variable or function pointer or reference
        llvm::GlobalVariable* global = module_->getGlobalVariable(node.name);
        if (global) {
            lastValue_ = builder_->CreateLoad(global->getValueType(), global, node.name.c_str());
            return;
        }
        std::cerr << "Identifier not found in symbol table: " << node.name << "\n";
        lastValue_ = nullptr;
        return;
    }
    lastValue_ = builder_->CreateLoad(alloca->getAllocatedType(), alloca, node.name.c_str());
}

void CodeGenerator::visit(BinaryExpr& node) {
    node.left->accept(*this);
    llvm::Value* lhs = lastValue_;
    node.right->accept(*this);
    llvm::Value* rhs = lastValue_;

    if (!lhs || !rhs) {
        lastValue_ = nullptr;
        return;
    }

    bool isFloat = lhs->getType()->isFloatTy() || lhs->getType()->isDoubleTy() ||
                   rhs->getType()->isFloatTy() || rhs->getType()->isDoubleTy();

    // Type promotion in LLVM IR if mismatched
    if (lhs->getType() != rhs->getType()) {
        if (isFloat) {
            if (lhs->getType()->isIntegerTy()) {
                lhs = builder_->CreateSIToFP(lhs, rhs->getType());
            } else if (rhs->getType()->isIntegerTy()) {
                rhs = builder_->CreateSIToFP(rhs, lhs->getType());
            } else if (lhs->getType()->isFloatTy() && rhs->getType()->isDoubleTy()) {
                lhs = builder_->CreateFPExt(lhs, rhs->getType());
            } else if (rhs->getType()->isFloatTy() && lhs->getType()->isDoubleTy()) {
                rhs = builder_->CreateFPExt(rhs, lhs->getType());
            }
        } else {
            // Integer promotion
            unsigned lhsBits = lhs->getType()->getIntegerBitWidth();
            unsigned rhsBits = rhs->getType()->getIntegerBitWidth();
            if (lhsBits < rhsBits) {
                lhs = builder_->CreateSExt(lhs, rhs->getType());
            } else {
                rhs = builder_->CreateSExt(rhs, lhs->getType());
            }
        }
    }

    switch (node.op) {
        case BinaryOp::Add:
            lastValue_ = isFloat ? builder_->CreateFAdd(lhs, rhs) : builder_->CreateAdd(lhs, rhs);
            break;
        case BinaryOp::Sub:
            lastValue_ = isFloat ? builder_->CreateFSub(lhs, rhs) : builder_->CreateSub(lhs, rhs);
            break;
        case BinaryOp::Mul:
            lastValue_ = isFloat ? builder_->CreateFMul(lhs, rhs) : builder_->CreateMul(lhs, rhs);
            break;
        case BinaryOp::Div:
            lastValue_ = isFloat ? builder_->CreateFDiv(lhs, rhs) : builder_->CreateSDiv(lhs, rhs);
            break;
        case BinaryOp::Mod:
            lastValue_ = isFloat ? builder_->CreateFRem(lhs, rhs) : builder_->CreateSRem(lhs, rhs);
            break;
        case BinaryOp::Equal:
            lastValue_ = isFloat ? builder_->CreateFCmpOEQ(lhs, rhs) : builder_->CreateICmpEQ(lhs, rhs);
            break;
        case BinaryOp::NotEqual:
            lastValue_ = isFloat ? builder_->CreateFCmpONE(lhs, rhs) : builder_->CreateICmpNE(lhs, rhs);
            break;
        case BinaryOp::Less:
            lastValue_ = isFloat ? builder_->CreateFCmpOLT(lhs, rhs) : builder_->CreateICmpSLT(lhs, rhs);
            break;
        case BinaryOp::Greater:
            lastValue_ = isFloat ? builder_->CreateFCmpOGT(lhs, rhs) : builder_->CreateICmpSGT(lhs, rhs);
            break;
        case BinaryOp::LessEqual:
            lastValue_ = isFloat ? builder_->CreateFCmpOLE(lhs, rhs) : builder_->CreateICmpSLE(lhs, rhs);
            break;
        case BinaryOp::GreaterEqual:
            lastValue_ = isFloat ? builder_->CreateFCmpOGE(lhs, rhs) : builder_->CreateICmpSGE(lhs, rhs);
            break;
        case BinaryOp::LogicalAnd:
            lastValue_ = builder_->CreateAnd(lhs, rhs);
            break;
        case BinaryOp::LogicalOr:
            lastValue_ = builder_->CreateOr(lhs, rhs);
            break;
        case BinaryOp::BitwiseAnd:
            lastValue_ = builder_->CreateAnd(lhs, rhs);
            break;
        case BinaryOp::BitwiseOr:
            lastValue_ = builder_->CreateOr(lhs, rhs);
            break;
        case BinaryOp::BitwiseXor:
            lastValue_ = builder_->CreateXor(lhs, rhs);
            break;
        case BinaryOp::ShiftLeft:
            lastValue_ = builder_->CreateShl(lhs, rhs);
            break;
        case BinaryOp::ShiftRight:
            lastValue_ = builder_->CreateAShr(lhs, rhs);
            break;
    }
}

void CodeGenerator::visit(UnaryExpr& node) {
    node.operand->accept(*this);
    llvm::Value* val = lastValue_;
    if (!val) return;

    switch (node.op) {
        case UnaryOp::Negate:
            lastValue_ = val->getType()->isFPOrFPVectorTy() ? builder_->CreateFNeg(val) : builder_->CreateNeg(val);
            break;
        case UnaryOp::LogicalNot:
            lastValue_ = builder_->CreateNot(val);
            break;
        case UnaryOp::BitwiseNot:
            lastValue_ = builder_->CreateNot(val);
            break;
        case UnaryOp::PreInc: {
            auto* ident = dynamic_cast<IdentifierExpr*>(node.operand.get());
            if (ident) {
                llvm::AllocaInst* alloca = getOrCreateAlloca(ident->name);
                llvm::Value* inc = builder_->CreateAdd(val, llvm::ConstantInt::get(val->getType(), 1));
                builder_->CreateStore(inc, alloca);
                lastValue_ = inc;
            }
            break;
        }
        case UnaryOp::PreDec: {
            auto* ident = dynamic_cast<IdentifierExpr*>(node.operand.get());
            if (ident) {
                llvm::AllocaInst* alloca = getOrCreateAlloca(ident->name);
                llvm::Value* dec = builder_->CreateSub(val, llvm::ConstantInt::get(val->getType(), 1));
                builder_->CreateStore(dec, alloca);
                lastValue_ = dec;
            }
            break;
        }
        case UnaryOp::PostInc: {
            auto* ident = dynamic_cast<IdentifierExpr*>(node.operand.get());
            if (ident) {
                llvm::AllocaInst* alloca = getOrCreateAlloca(ident->name);
                llvm::Value* inc = builder_->CreateAdd(val, llvm::ConstantInt::get(val->getType(), 1));
                builder_->CreateStore(inc, alloca);
                lastValue_ = val; // Return original value
            }
            break;
        }
        case UnaryOp::PostDec: {
            auto* ident = dynamic_cast<IdentifierExpr*>(node.operand.get());
            if (ident) {
                llvm::AllocaInst* alloca = getOrCreateAlloca(ident->name);
                llvm::Value* dec = builder_->CreateSub(val, llvm::ConstantInt::get(val->getType(), 1));
                builder_->CreateStore(dec, alloca);
                lastValue_ = val; // Return original value
            }
            break;
        }
    }
}

void CodeGenerator::visit(CallExpr& node) {
    llvm::Function* calleeFn = module_->getFunction(node.callee);
    if (!calleeFn) {
        std::cerr << "Unknown function referenced: " << node.callee << "\n";
        lastValue_ = nullptr;
        return;
    }

    std::vector<llvm::Value*> argsV;
    for (unsigned i = 0, e = node.arguments.size(); i != e; ++i) {
        node.arguments[i]->accept(*this);
        if (!lastValue_) return;
        argsV.push_back(lastValue_);
    }

    lastValue_ = builder_->CreateCall(calleeFn, argsV);
}

void CodeGenerator::visit(AssignExpr& node) {
    node.value->accept(*this);
    llvm::Value* val = lastValue_;
    if (!val) return;

    llvm::AllocaInst* alloca = getOrCreateAlloca(node.target);
    if (alloca) {
        builder_->CreateStore(val, alloca);
    } else {
        llvm::GlobalVariable* global = module_->getGlobalVariable(node.target);
        if (global) {
            builder_->CreateStore(val, global);
        } else {
            std::cerr << "Assign targets non-existent symbol: " << node.target << "\n";
        }
    }
    lastValue_ = val;
}

// ═══════════════════════════════════════════════════════════════════════════
// Statement Visitors (CodeGen)
// ═══════════════════════════════════════════════════════════════════════════

void CodeGenerator::visit(ExprStmt& node) {
    if (node.expression) {
        node.expression->accept(*this);
    }
}

void CodeGenerator::visit(VarDeclStmt& node) {
    llvm::Type* llvmType = toLLVMType(node.type);
    llvm::AllocaInst* alloca = createEntryBlockAlloca(currentFunction_, node.name, llvmType);
    namedValues_[node.name] = alloca;

    if (node.initializer) {
        node.initializer->accept(*this);
        llvm::Value* initVal = lastValue_;
        if (initVal) {
            builder_->CreateStore(initVal, alloca);
        }
    }
}

void CodeGenerator::visit(ReturnStmt& node) {
    if (node.value) {
        node.value->accept(*this);
        builder_->CreateRet(lastValue_);
    } else {
        builder_->CreateRetVoid();
    }
}

void CodeGenerator::visit(IfStmt& node) {
    node.condition->accept(*this);
    llvm::Value* condV = lastValue_;
    if (!condV) return;

    // Convert to boolean if it isn't
    if (!condV->getType()->isIntegerTy(1)) {
        condV = builder_->CreateICmpNE(condV, llvm::ConstantInt::get(condV->getType(), 0), "ifcond");
    }

    llvm::Function* theFunction = builder_->GetInsertBlock()->getParent();

    llvm::BasicBlock* thenBB = llvm::BasicBlock::Create(*context_, "then", theFunction);
    llvm::BasicBlock* elseBB = llvm::BasicBlock::Create(*context_, "else");
    llvm::BasicBlock* mergeBB = llvm::BasicBlock::Create(*context_, "ifcont");

    if (node.elseBranch) {
        builder_->CreateCondBr(condV, thenBB, elseBB);
    } else {
        builder_->CreateCondBr(condV, thenBB, mergeBB);
    }

    // Emit 'then' value
    builder_->SetInsertPoint(thenBB);
    node.thenBranch->accept(*this);
    if (!builder_->GetInsertBlock()->getTerminator()) {
        builder_->CreateBr(mergeBB);
    }

    // Emit 'else' value
    if (node.elseBranch) {
        theFunction->insert(theFunction->end(), elseBB);
        builder_->SetInsertPoint(elseBB);
        node.elseBranch->accept(*this);
        if (!builder_->GetInsertBlock()->getTerminator()) {
            builder_->CreateBr(mergeBB);
        }
    }

    // Emit merge block
    theFunction->insert(theFunction->end(), mergeBB);
    builder_->SetInsertPoint(mergeBB);
}

void CodeGenerator::visit(WhileStmt& node) {
    llvm::Function* theFunction = builder_->GetInsertBlock()->getParent();

    llvm::BasicBlock* condBB = llvm::BasicBlock::Create(*context_, "whilecond", theFunction);
    llvm::BasicBlock* loopBB = llvm::BasicBlock::Create(*context_, "loop");
    llvm::BasicBlock* afterBB = llvm::BasicBlock::Create(*context_, "afterloop");

    builder_->CreateBr(condBB);

    // Cond BB
    builder_->SetInsertPoint(condBB);
    node.condition->accept(*this);
    llvm::Value* condV = lastValue_;
    if (!condV) return;
    if (!condV->getType()->isIntegerTy(1)) {
        condV = builder_->CreateICmpNE(condV, llvm::ConstantInt::get(condV->getType(), 0), "loopcond");
    }
    builder_->CreateCondBr(condV, loopBB, afterBB);

    // Loop BB
    theFunction->insert(theFunction->end(), loopBB);
    builder_->SetInsertPoint(loopBB);

    loopStack_.push({afterBB, condBB});
    node.body->accept(*this);
    loopStack_.pop();

    if (!builder_->GetInsertBlock()->getTerminator()) {
        builder_->CreateBr(condBB);
    }

    // After loop
    theFunction->insert(theFunction->end(), afterBB);
    builder_->SetInsertPoint(afterBB);
}

void CodeGenerator::visit(ForStmt& node) {
    llvm::Function* theFunction = builder_->GetInsertBlock()->getParent();

    llvm::BasicBlock* condBB = llvm::BasicBlock::Create(*context_, "forcond", theFunction);
    llvm::BasicBlock* loopBB = llvm::BasicBlock::Create(*context_, "forloop");
    llvm::BasicBlock* incBB = llvm::BasicBlock::Create(*context_, "forinc");
    llvm::BasicBlock* afterBB = llvm::BasicBlock::Create(*context_, "afterfor");

    // Init
    if (node.init) {
        node.init->accept(*this);
    }
    builder_->CreateBr(condBB);

    // Cond
    builder_->SetInsertPoint(condBB);
    if (node.condition) {
        node.condition->accept(*this);
        llvm::Value* condV = lastValue_;
        if (!condV->getType()->isIntegerTy(1)) {
            condV = builder_->CreateICmpNE(condV, llvm::ConstantInt::get(condV->getType(), 0));
        }
        builder_->CreateCondBr(condV, loopBB, afterBB);
    } else {
        builder_->CreateBr(loopBB);
    }

    // Loop BB
    theFunction->insert(theFunction->end(), loopBB);
    builder_->SetInsertPoint(loopBB);

    loopStack_.push({afterBB, incBB});
    node.body->accept(*this);
    loopStack_.pop();

    if (!builder_->GetInsertBlock()->getTerminator()) {
        builder_->CreateBr(incBB);
    }

    // Inc BB
    theFunction->insert(theFunction->end(), incBB);
    builder_->SetInsertPoint(incBB);
    if (node.increment) {
        node.increment->accept(*this);
    }
    builder_->CreateBr(condBB);

    // After For
    theFunction->insert(theFunction->end(), afterBB);
    builder_->SetInsertPoint(afterBB);
}

void CodeGenerator::visit(BreakStmt& node) {
    if (!loopStack_.empty()) {
        builder_->CreateBr(loopStack_.top().breakBlock);
    }
}

void CodeGenerator::visit(ContinueStmt& node) {
    if (!loopStack_.empty()) {
        builder_->CreateBr(loopStack_.top().continueBlock);
    }
}

void CodeGenerator::visit(CompoundStmt& node) {
    for (auto& stmt : node.statements) {
        stmt->accept(*this);
    }
}

// ═══════════════════════════════════════════════════════════════════════════
// Declaration Visitors (CodeGen)
// ═══════════════════════════════════════════════════════════════════════════

void CodeGenerator::visit(FunctionDecl& node) {
    std::vector<llvm::Type*> argTypes;
    for (const auto& p : node.params) {
        argTypes.push_back(toLLVMType(p.type));
    }

    llvm::FunctionType* fnType = llvm::FunctionType::get(
        toLLVMType(node.returnType),
        argTypes,
        node.isVariadic
    );

    llvm::Function* function = llvm::Function::Create(
        fnType,
        llvm::Function::ExternalLinkage,
        node.name,
        *module_
    );

    unsigned idx = 0;
    for (auto& arg : function->args()) {
        arg.setName(node.params[idx++].name);
    }

    if (!node.body) {
        return;
    }

    llvm::BasicBlock* entry = llvm::BasicBlock::Create(*context_, "entry", function);
    builder_->SetInsertPoint(entry);

    currentFunction_ = function;
    namedValues_.clear();

    // Allocate storage for each parameter & store initial values
    idx = 0;
    for (auto& arg : function->args()) {
        llvm::AllocaInst* alloca = createEntryBlockAlloca(function, std::string(arg.getName()), arg.getType());
        builder_->CreateStore(&arg, alloca);
        namedValues_[std::string(arg.getName())] = alloca;
    }

    node.body->accept(*this);

    // Ensure we always have a return statement
    if (!builder_->GetInsertBlock()->getTerminator()) {
        if (node.returnType.base == BaseType::Void) {
            builder_->CreateRetVoid();
        } else {
            builder_->CreateRet(llvm::Constant::getNullValue(toLLVMType(node.returnType)));
        }
    }

    llvm::verifyFunction(*function);
}

void CodeGenerator::visit(ExternDecl& node) {
    std::vector<llvm::Type*> argTypes;
    for (const auto& p : node.params) {
        argTypes.push_back(toLLVMType(p.type));
    }

    llvm::FunctionType* fnType = llvm::FunctionType::get(
        toLLVMType(node.returnType),
        argTypes,
        node.isVariadic
    );

    llvm::Function::Create(
        fnType,
        llvm::Function::ExternalLinkage,
        node.name,
        *module_
    );
}

void CodeGenerator::visit(TranslationUnit& node) {
    for (auto& decl : node.declarations) {
        if (decl) decl->accept(*this);
    }
}

} // namespace compiler
