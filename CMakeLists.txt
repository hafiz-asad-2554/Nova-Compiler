cmake_minimum_required(VERSION 3.20)
project(Compiler VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Find LLVM package
find_package(LLVM REQUIRED CONFIG)

message(STATUS "Found LLVM ${LLVM_PACKAGE_VERSION}")
message(STATUS "LLVM definitions: ${LLVM_DEFINITIONS}")
message(STATUS "LLVM include dirs: ${LLVM_INCLUDE_DIRS}")
message(STATUS "LLVM library dirs: ${LLVM_LIBRARY_DIRS}")

include_directories(${LLVM_INCLUDE_DIRS})
add_definitions(${LLVM_DEFINITIONS})

# Link libraries settings
llvm_map_components_to_libnames(llvm_libs
    support
    core
    irreader
    codegen
    target
    native
    linker
    ipo
)

include_directories(include)

# Source files
set(SOURCES
    src/common/Error.cpp
    src/lexer/Token.cpp
    src/lexer/Lexer.cpp
    src/parser/AST.cpp
    src/parser/Parser.cpp
    src/semantic/SymbolTable.cpp
    src/semantic/SemanticAnalyzer.cpp
    src/codegen/CodeGen.cpp
    src/driver/Driver.cpp
    src/main.cpp
)

# Executable target
add_executable(compiler ${SOURCES})

# Target compiler flags
if(MSVC)
    target_compile_options(compiler PRIVATE /W4 /WX /EHsc)
else()
    target_compile_options(compiler PRIVATE -Wall -Wextra -Werror -pedantic)
endif()

# Target link libraries
target_link_libraries(compiler PRIVATE ${llvm_libs})

# Enable testing support
enable_testing()
add_subdirectory(tests)
