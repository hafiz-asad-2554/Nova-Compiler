/// @file Driver.cpp
/// @brief CLI options parsing and driver pipeline orchestration.
/// @author Hafiz Muhammad Asad Mustafa

#include "driver/Driver.h"
#include "lexer/Lexer.h"
#include "parser/Parser.h"
#include "semantic/SemanticAnalyzer.h"
#include "codegen/CodeGen.h"
#include "common/Error.h"

#include <iostream>
#include <fstream>
#include <sstream>
#include <filesystem>

#ifdef _WIN32
#include <process.h>
#else
#include <unistd.h>
#include <sys/wait.h>
#endif

namespace compiler {

CompilerOptions parseCommandLine(int argc, char* argv[]) {
    CompilerOptions opts;
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "-h" || arg == "--help") {
            opts.showHelp = true;
        } else if (arg == "--version") {
            opts.showVersion = true;
        } else if (arg == "-v" || arg == "--verbose") {
            opts.verbose = true;
        } else if (arg == "-Wall") {
            opts.warningsAll = true;
        } else if (arg == "--emit-ir") {
            opts.emitIR = true;
        } else if (arg == "-c") {
            opts.emitObj = true;
        } else if (arg == "-O0") {
            opts.optimizeLevel = 0;
        } else if (arg == "-O1") {
            opts.optimizeLevel = 1;
        } else if (arg == "-O2") {
            opts.optimizeLevel = 2;
        } else if (arg == "-O3") {
            opts.optimizeLevel = 3;
        } else if (arg == "-o") {
            if (i + 1 < argc) {
                opts.outputFile = argv[++i];
            } else {
                DiagnosticEngine::instance().report(DiagLevel::Fatal, {}, "missing argument after '-o'");
            }
        } else if (arg.rfind("--target=", 0) == 0) {
            opts.targetTriple = arg.substr(9);
        } else if (arg[0] == '-') {
            DiagnosticEngine::instance().report(DiagLevel::Warning, {}, "unknown command line option '" + arg + "'");
        } else {
            opts.inputFile = arg;
        }
    }
    return opts;
}

void printHelp() {
    std::cout << "Compiler - C++ to Native Code Compiler via LLVM\n"
              << "Usage: compiler [options] <input_file.cpp>\n\n"
              << "Options:\n"
              << "  -h, --help            Show this help message\n"
              << "  --version             Show compiler version\n"
              << "  -o <file>             Specify output file name\n"
              << "  -Wall                 Enable all compiler warnings\n"
              << "  -O0, -O1, -O2, -O3    Specify optimization level (default: -O0)\n"
              << "  -c                    Compile and assemble only; do not link\n"
              << "  --emit-ir             Emit LLVM Intermediate Representation (.ll)\n"
              << "  --target=<triple>     Target triple (e.g. x86_64-pc-windows-msvc)\n"
              << "  -v, --verbose         Enable verbose logging\n";
}

void printVersion() {
    std::cout << "Compiler v1.0.0 — by Hafiz Muhammad Asad Mustafa\n"
              << "LLVM backend " << LLVM_VERSION_STRING << "\n";
}

int runCompiler(const CompilerOptions& opts) {
    if (opts.inputFile.empty()) {
        std::cerr << "compiler: fatal error: no input files\n";
        return 1;
    }

    // Read input file
    std::ifstream inFile(opts.inputFile);
    if (!inFile.is_open()) {
        std::cerr << "compiler: fatal error: could not open input file '" << opts.inputFile << "'\n";
        return 1;
    }
    
    std::stringstream buffer;
    buffer << inFile.rdbuf();
    std::string source = buffer.str();
    inFile.close();

    if (opts.verbose) {
        std::cout << "[Compiler] Tokenizing input...\n";
    }

    // 1. Lexical Analysis
    Lexer lexer(source, opts.inputFile);
    
    if (opts.verbose) {
        std::cout << "[Compiler] Parsing stream...\n";
    }

    // 2. Syntax Analysis (Parser)
    Parser parser(lexer);
    auto ast = parser.parseTranslationUnit();

    if (DiagnosticEngine::instance().hasErrors()) {
        DiagnosticEngine::instance().flush();
        return 1;
    }

    if (opts.verbose) {
        std::cout << "[Compiler] Performing Semantic Analysis...\n";
    }

    // 3. Semantic Analysis
    SemanticAnalyzer sem;
    if (!sem.analyze(*ast)) {
        DiagnosticEngine::instance().flush();
        return 1;
    }

    if (opts.verbose) {
        std::cout << "[Compiler] Generating LLVM IR...\n";
    }

    // 4. LLVM IR Generation
    CodeGenerator codegen("compiler_module", opts.targetTriple);
    if (!codegen.generate(*ast)) {
        std::cerr << "compiler: error: LLVM IR verification failed\n";
        return 1;
    }

    // 5. Optimization
    if (opts.optimizeLevel > 0) {
        if (opts.verbose) {
            std::cout << "[Compiler] Optimizing LLVM module (level: " << opts.optimizeLevel << ")...\n";
        }
        codegen.optimize(opts.optimizeLevel);
    }

    // Output options
    if (opts.emitIR) {
        std::string irFile = std::filesystem::path(opts.inputFile).replace_extension(".ll").string();
        if (opts.verbose) {
            std::cout << "[Compiler] Writing LLVM IR to " << irFile << "\n";
        }
        codegen.emitIR(irFile);
    }

    std::string objFile = opts.emitObj ? opts.outputFile : "temp_object_file.o";
    if (opts.emitObj && std::filesystem::path(objFile).extension().empty()) {
#ifdef _WIN32
        objFile += ".obj";
#else
        objFile += ".o";
#endif
    }

    if (opts.verbose) {
        std::cout << "[Compiler] Emitting object file to " << objFile << "\n";
    }

    if (!codegen.emitObjectCode(objFile)) {
        std::cerr << "compiler: error: Failed to emit object code\n";
        return 1;
    }

    // 6. Linking (if not compile-only)
    if (!opts.emitObj) {
        if (opts.verbose) {
            std::cout << "[Compiler] Linking executable to " << opts.outputFile << "...\n";
        }
        
        // Link object file to produce binary executable.
        // We use system compiler/linker (gcc, clang, or msvc cl/link) for cross-platform convenience.
        std::string linkCmd;
#ifdef _WIN32
        linkCmd = "clang++ " + objFile + " -o " + opts.outputFile;
#else
        linkCmd = "clang++ " + objFile + " -o " + opts.outputFile + " -lm";
#endif

        if (opts.verbose) {
            std::cout << "[Compiler] Running link command: " << linkCmd << "\n";
        }

        int status = std::system(linkCmd.c_str());
        
        // Clean up temporary object file
        std::filesystem::remove(objFile);

        if (status != 0) {
            std::cerr << "compiler: error: linker finished with non-zero exit code: " << status << "\n";
            return status;
        }
    }

    if (opts.verbose) {
        std::cout << "[Compiler] Compilation finished successfully!\n";
    }

    return 0;
}

} // namespace compiler
