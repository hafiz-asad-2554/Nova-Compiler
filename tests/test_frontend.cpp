// tests/test_frontend.cpp
// Simple test driver for Lexer, Parser, and Semantic Analyzer.
// Does not require LLVM to build or verify the frontend compiler pipeline.

#include "lexer/Lexer.h"
#include "parser/Parser.h"
#include "semantic/SemanticAnalyzer.h"
#include "common/Error.h"

#include <iostream>
#include <fstream>
#include <sstream>
#include <filesystem>
#include <string>

using namespace compiler;

bool runFrontendTest(const std::string& filePath) {
    std::cout << "\n========================================\n";
    std::cout << "[Test] Running frontend check on: " << filePath << "\n";
    std::cout << "========================================\n";

    // Read source
    std::ifstream inFile(filePath);
    if (!inFile.is_open()) {
        std::cerr << "Error: Could not open test file: " << filePath << "\n";
        return false;
    }
    std::stringstream buffer;
    buffer << inFile.rdbuf();
    std::string source = buffer.str();
    inFile.close();

    // Reset diagnostic engine
    // (Ensure we start fresh for each file)
    
    std::cout << "[Step 1] Lexical Analysis...\n";
    Lexer lexer(source, filePath);
    
    // Parse
    std::cout << "[Step 2] Parsing AST...\n";
    Parser parser(lexer);
    auto ast = parser.parseTranslationUnit();

    if (DiagnosticEngine::instance().hasErrors()) {
        std::cerr << "[Result] Parsing failed with errors:\n";
        DiagnosticEngine::instance().flush();
        return false;
    }

    std::cout << "[Step 3] Semantic Analysis...\n";
    SemanticAnalyzer analyzer;
    bool semSuccess = analyzer.analyze(*ast);

    if (DiagnosticEngine::instance().hasErrors() || !semSuccess) {
        std::cerr << "[Result] Semantic checking failed with errors:\n";
        DiagnosticEngine::instance().flush();
        return false;
    }

    std::cout << "\033[1;32m[SUCCESS]\033[0m Frontend checks passed for " << filePath << "\n";
    return true;
}

int main() {
    std::vector<std::string> sampleFiles = {
        "../tests/samples/hello.cpp",
        "../tests/samples/arithmetic.cpp",
        "../tests/samples/control_flow.cpp",
        "../tests/samples/fibonacci.cpp"
    };

    int passed = 0;
    int total = 0;

    for (const auto& file : sampleFiles) {
        total++;
        if (runFrontendTest(file)) {
            passed++;
        }
    }

    std::cout << "\n========================================\n";
    std::cout << "Test Summary: " << passed << "/" << total << " tests passed.\n";
    std::cout << "========================================\n";

    return (passed == total) ? 0 : 1;
}
