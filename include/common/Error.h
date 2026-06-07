#pragma once
/// @file Error.h
/// @brief Centralized error reporting and diagnostic engine.
///
/// All compiler phases report errors through this module. Errors are accumulated
/// and printed to stderr with source locations. The compiler does NOT crash on
/// errors; it continues to collect as many diagnostics as possible.

#include "SourceLocation.h"
#include <string>
#include <vector>
#include <iostream>
#include <sstream>

namespace compiler {

/// Severity levels for compiler diagnostics.
enum class DiagLevel {
    Note,
    Warning,
    Error,
    Fatal
};

/// A single diagnostic message with location and severity.
struct Diagnostic {
    DiagLevel      level;
    SourceLocation location;
    std::string    message;

    [[nodiscard]] std::string format() const;
};

/// Global diagnostic engine — collects and reports all compiler diagnostics.
class DiagnosticEngine {
public:
    static DiagnosticEngine& instance();

    /// Report a diagnostic at the given location.
    void report(DiagLevel level, const SourceLocation& loc, const std::string& msg);

    /// Convenience helpers.
    void error(const SourceLocation& loc, const std::string& msg);
    void warning(const SourceLocation& loc, const std::string& msg);
    void note(const SourceLocation& loc, const std::string& msg);

    /// Print all accumulated diagnostics to stderr.
    void flush();

    /// Query state.
    [[nodiscard]] bool hasErrors() const { return errorCount_ > 0; }
    [[nodiscard]] uint32_t errorCount() const { return errorCount_; }
    [[nodiscard]] uint32_t warningCount() const { return warningCount_; }

    /// Reset all state (useful between compilation units or tests).
    void reset();

private:
    DiagnosticEngine() = default;

    std::vector<Diagnostic> diagnostics_;
    uint32_t errorCount_   = 0;
    uint32_t warningCount_ = 0;
};

} // namespace compiler
