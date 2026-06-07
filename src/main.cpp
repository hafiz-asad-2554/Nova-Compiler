/// @file main.cpp
/// @brief Main entry point of the Compiler compiler.

#include "driver/Driver.h"
#include <iostream>

int main(int argc, char* argv[]) {
    compiler::CompilerOptions opts = compiler::parseCommandLine(argc, argv);

    if (opts.showHelp) {
        compiler::printHelp();
        return 0;
    }

    if (opts.showVersion) {
        compiler::printVersion();
        return 0;
    }

    return compiler::runCompiler(opts);
}
