#pragma once
/// @file Driver.h
/// @brief Compiler driver — manages the full compilation pipeline.

#include <string>
#include <vector>

namespace compiler {

/// Command-line options parsed by the driver.
struct CompilerOptions {
    std::string inputFile;
    std::string outputFile    = "a.out";
    int         optimizeLevel = 0;     // -O0, -O1, -O2, -O3
    bool        emitIR        = false; // --emit-ir
    bool        emitObj       = false; // -c
    bool        verbose       = false; // -v
    bool        warningsAll   = false; // -Wall
    std::string targetTriple;          // --target=x86_64-linux-gnu
    bool        showHelp      = false;
    bool        showVersion   = false;
};

/// Parse command-line arguments into CompilerOptions.
CompilerOptions parseCommandLine(int argc, char* argv[]);

/// Print usage/help text.
void printHelp();

/// Print version information.
void printVersion();

/// Run the full compilation pipeline.
/// Returns 0 on success, non-zero on failure.
int runCompiler(const CompilerOptions& opts);

} // namespace compiler
