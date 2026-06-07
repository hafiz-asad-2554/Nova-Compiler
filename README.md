# Compiler — C++ to Native Code Compiler

> **Semester Project** | 7th Semester — Section B  
> Department of Computer Science  
> The Islamia University of Bahawalpur, Bahawalnagar Campus

---

## Author Information

| Field            | Details                                      |
|------------------|----------------------------------------------|
| **Name**         | Hafiz Muhammad Asad Mustafa                  |
| **Roll No.**     | S23NDOCS1M01042                               |
| **Semester**     | 7th Semester — Section B                      |
| **Subject**      | Compiler Construction                         |
| **Department**   | Department of Computer Science                |
| **University**   | The Islamia University of Bahawalpur          |
| **Campus**       | Bahawalnagar Campus                           |
| **Phone**        | 0303-2554632                                  |
| **Email**        | hafizasad2554@gmail.com                       |

---

## Project Overview

This project implements a **production-grade C++ compiler** capable of compiling a meaningful subset of the C++ programming language into **native machine code** for x86_64 and ARM64 architectures. The compiler leverages the **LLVM** backend infrastructure for code generation, optimization, and cross-platform binary emission.

### Compilation Pipeline

The compiler follows a classical **six-phase** translation pipeline:

```
Source Code (.cpp)
       │
       ▼
┌──────────────┐
│  1. Lexer    │  Tokenizes source code into a stream of tokens
│  (Scanner)   │  (keywords, identifiers, literals, operators)
└──────┬───────┘
       │
       ▼
┌──────────────┐
│  2. Parser   │  Builds an Abstract Syntax Tree (AST) using
│  (Syntax)    │  recursive descent + Pratt expression parsing
└──────┬───────┘
       │
       ▼
┌──────────────┐
│  3. Semantic │  Type checking, scope resolution, symbol table
│  Analyzer    │  management, implicit type conversion rules
└──────┬───────┘
       │
       ▼
┌──────────────┐
│  4. LLVM IR  │  Translates the validated AST into LLVM
│  Generator   │  Intermediate Representation using IRBuilder
└──────┬───────┘
       │
       ▼
┌──────────────┐
│  5. LLVM     │  Applies configurable optimization passes
│  Optimizer   │  (O0, O1, O2, O3) via LLVM PassBuilder
└──────┬───────┘
       │
       ▼
┌──────────────┐
│  6. Machine  │  Emits native object code (.o/.obj) and
│  Code Gen    │  links into platform executables (ELF/PE/Mach-O)
└──────────────┘
```

### Key Features

- **Handwritten Lexer**: Scans C++ source files into tokens — supporting keywords, multi-character operators (`==`, `!=`, `<=`, `>=`, `&&`, `||`, `++`, `--`), string/char/integer/float literals, comments, and preprocessor directives.
- **Recursive Descent Parser**: Implements a top-down parser with **Pratt operator-precedence climbing** for correct mathematical, logical, and comparison operator associativity and precedence.
- **Semantic Analysis**: Scoped symbol table with nested block scopes, type checking with implicit promotion (int → float → double), function signature validation, and return-type verification.
- **LLVM Backend Code Generation**: Uses the LLVM C++ API (`IRBuilder`, `Module`, `Function`, `BasicBlock`) to generate optimized LLVM IR. Supports control flow (`if/else`, `while`, `for`, `break`, `continue`), function calls, global/local variables, and arithmetic operations.
- **Cross-Platform Targets**: Generates native binaries for **x86_64** and **ARM64** via LLVM's target infrastructure.
- **Diagnostic Engine**: Color-coded error and warning messages with file name, line number, and column tracking.
- **CLI Driver**: Full command-line interface with flags (`-o`, `-Wall`, `-O2`, `-O3`, `--emit-ir`, `-c`, `--target=`, `-v`).

---

## Project Structure

```
Compiler/
├── CMakeLists.txt              # Build configuration (CMake + LLVM)
├── README.md                   # This file
│
├── include/                    # Header files
│   ├── common/
│   │   ├── SourceLocation.h    # Source position tracking
│   │   └── Error.h             # Diagnostic engine
│   ├── lexer/
│   │   ├── Token.h             # Token types & keyword table
│   │   └── Lexer.h             # Lexical analyzer interface
│   ├── parser/
│   │   ├── AST.h               # Abstract Syntax Tree node hierarchy
│   │   └── Parser.h            # Recursive descent parser
│   ├── semantic/
│   │   ├── SymbolTable.h       # Scoped symbol table
│   │   └── SemanticAnalyzer.h  # Type checker & scope validator
│   ├── codegen/
│   │   └── CodeGen.h           # LLVM IR generator (Visitor pattern)
│   └── driver/
│       └── Driver.h            # CLI driver & options
│
├── src/                        # Source implementations
│   ├── common/Error.cpp
│   ├── lexer/Token.cpp
│   ├── lexer/Lexer.cpp
│   ├── parser/AST.cpp
│   ├── parser/Parser.cpp
│   ├── semantic/SymbolTable.cpp
│   ├── semantic/SemanticAnalyzer.cpp
│   ├── codegen/CodeGen.cpp
│   ├── driver/Driver.cpp
│   └── main.cpp                # Entry point
│
└── tests/                      # Test suite
    ├── test_lexer.cpp          # Lexer unit tests
    ├── test_frontend.cpp       # Parser + Semantic integration test
    └── samples/                # Sample C++ programs to compile
        ├── hello.cpp
        ├── arithmetic.cpp
        ├── control_flow.cpp
        └── fibonacci.cpp
```

---

## Technology Stack

| Component       | Technology                                   |
|-----------------|----------------------------------------------|
| Language        | C++20 (ISO/IEC 14882:2020)                   |
| Backend         | LLVM (Latest Stable)                         |
| Build System    | CMake 3.20+                                  |
| Parser Type     | Recursive Descent + Pratt Parsing            |
| Design Patterns | Visitor Pattern, Singleton (DiagnosticEngine)|

---

## How to Build

### Prerequisites
- CMake 3.20+
- LLVM SDK (development headers + libraries)
- C++20 compatible compiler (Clang 13+ or GCC 11+ or MSVC 2022)

### Build Commands
```bash
mkdir build
cd build
cmake -DCMAKE_BUILD_TYPE=Release ..
cmake --build . --config Release
```

---

## How to Test

### 1. Run Lexer Unit Tests
```bash
cd build
ctest --output-on-failure
```

### 2. Compile Sample Programs
```bash
# Hello World
./compiler -o hello ../tests/samples/hello.cpp
./hello

# Arithmetic & Type Promotion
./compiler -o arith ../tests/samples/arithmetic.cpp
./arith

# Control Flow (if/else, while, for, break, continue)
./compiler -o control ../tests/samples/control_flow.cpp
./control

# Recursive Fibonacci
./compiler -o fib ../tests/samples/fibonacci.cpp
./fib
```

### 3. Inspect Generated LLVM IR
```bash
./compiler --emit-ir ../tests/samples/hello.cpp
# Opens hello.ll — human-readable LLVM IR
```

---

## License

This project was developed as a semester project for academic purposes at The Islamia University of Bahawalpur, Bahawalnagar Campus.

---

**© 2026 Hafiz Muhammad Asad Mustafa — All Rights Reserved**
