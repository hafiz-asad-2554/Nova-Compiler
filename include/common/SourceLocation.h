#pragma once
/// @file SourceLocation.h
/// @brief Tracks positions within source files for diagnostic reporting.

#include <string>
#include <cstdint>

namespace compiler {

/// Represents a precise location in a source file.
struct SourceLocation {
    std::string filename;
    uint32_t    line   = 1;
    uint32_t    column = 1;

    SourceLocation() = default;
    SourceLocation(std::string file, uint32_t ln, uint32_t col)
        : filename(std::move(file)), line(ln), column(col) {}

    /// Human-readable representation: "file.cpp:10:5"
    [[nodiscard]] std::string toString() const {
        return filename + ":" + std::to_string(line) + ":" + std::to_string(column);
    }
};

/// Represents a range of source text (start → end).
struct SourceRange {
    SourceLocation start;
    SourceLocation end;
};

} // namespace compiler
