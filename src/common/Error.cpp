/// @file Error.cpp
/// @brief Implementation of the diagnostic engine.

#include "common/Error.h"
#include <iostream>

namespace compiler {

std::string Diagnostic::format() const {
    std::string prefix;
    switch (level) {
        case DiagLevel::Note:    prefix = "\033[36mnote\033[0m";    break;
        case DiagLevel::Warning: prefix = "\033[33mwarning\033[0m"; break;
        case DiagLevel::Error:   prefix = "\033[31merror\033[0m";   break;
        case DiagLevel::Fatal:   prefix = "\033[1;31mfatal\033[0m"; break;
    }

    std::string result;
    if (!location.filename.empty()) {
        result += "\033[1m" + location.toString() + ":\033[0m ";
    }
    result += prefix + ": " + message;
    return result;
}

DiagnosticEngine& DiagnosticEngine::instance() {
    static DiagnosticEngine engine;
    return engine;
}

void DiagnosticEngine::report(DiagLevel level, const SourceLocation& loc,
                               const std::string& msg) {
    diagnostics_.push_back({level, loc, msg});

    if (level == DiagLevel::Error || level == DiagLevel::Fatal) {
        ++errorCount_;
    } else if (level == DiagLevel::Warning) {
        ++warningCount_;
    }

    // Print immediately for real-time feedback
    std::cerr << diagnostics_.back().format() << "\n";
}

void DiagnosticEngine::error(const SourceLocation& loc, const std::string& msg) {
    report(DiagLevel::Error, loc, msg);
}

void DiagnosticEngine::warning(const SourceLocation& loc, const std::string& msg) {
    report(DiagLevel::Warning, loc, msg);
}

void DiagnosticEngine::note(const SourceLocation& loc, const std::string& msg) {
    report(DiagLevel::Note, loc, msg);
}

void DiagnosticEngine::flush() {
    // Already printed in report(), but provide summary
    if (errorCount_ > 0 || warningCount_ > 0) {
        std::cerr << "\n";
        if (errorCount_ > 0) {
            std::cerr << errorCount_ << " error(s)";
        }
        if (warningCount_ > 0) {
            if (errorCount_ > 0) std::cerr << ", ";
            std::cerr << warningCount_ << " warning(s)";
        }
        std::cerr << " generated.\n";
    }
}

void DiagnosticEngine::reset() {
    diagnostics_.clear();
    errorCount_ = 0;
    warningCount_ = 0;
}

} // namespace compiler
