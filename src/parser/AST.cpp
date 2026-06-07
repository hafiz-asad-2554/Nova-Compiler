/// @file AST.cpp
/// @brief AST utility implementations (type conversion, display).

#include "parser/AST.h"

namespace compiler {

const char* baseTypeToString(BaseType type) {
    switch (type) {
        case BaseType::Int:     return "int";
        case BaseType::Float:   return "float";
        case BaseType::Double:  return "double";
        case BaseType::Char:    return "char";
        case BaseType::Bool:    return "bool";
        case BaseType::Void:    return "void";
        case BaseType::String:  return "string";
        case BaseType::Unknown: return "<unknown>";
    }
    return "<unknown>";
}

BaseType stringToBaseType(const std::string& name) {
    if (name == "int")    return BaseType::Int;
    if (name == "float")  return BaseType::Float;
    if (name == "double") return BaseType::Double;
    if (name == "char")   return BaseType::Char;
    if (name == "bool")   return BaseType::Bool;
    if (name == "void")   return BaseType::Void;
    if (name == "string") return BaseType::String;
    return BaseType::Unknown;
}

std::string TypeSpec::toString() const {
    std::string result;
    if (isConst) result += "const ";
    result += baseTypeToString(base);
    if (isPointer) result += "*";
    if (isArray) {
        result += "[" + std::to_string(arraySize) + "]";
    }
    return result;
}

bool TypeSpec::isNumeric() const {
    return base == BaseType::Int || base == BaseType::Float ||
           base == BaseType::Double || base == BaseType::Char;
}

bool TypeSpec::isIntegral() const {
    return base == BaseType::Int || base == BaseType::Char || base == BaseType::Bool;
}

bool TypeSpec::isFloatingPoint() const {
    return base == BaseType::Float || base == BaseType::Double;
}

bool TypeSpec::operator==(const TypeSpec& other) const {
    return base == other.base && isConst == other.isConst &&
           isPointer == other.isPointer && isArray == other.isArray;
}

bool TypeSpec::operator!=(const TypeSpec& other) const {
    return !(*this == other);
}

bool TypeSpec::isCompatibleWith(const TypeSpec& other) const {
    if (*this == other) return true;
    // Numeric types are compatible with each other (implicit conversion)
    if (isNumeric() && other.isNumeric()) return true;
    // Bool can be used as numeric
    if ((base == BaseType::Bool && other.isNumeric()) ||
        (isNumeric() && other.base == BaseType::Bool)) return true;
    return false;
}

const char* binaryOpToString(BinaryOp op) {
    switch (op) {
        case BinaryOp::Add:          return "+";
        case BinaryOp::Sub:          return "-";
        case BinaryOp::Mul:          return "*";
        case BinaryOp::Div:          return "/";
        case BinaryOp::Mod:          return "%";
        case BinaryOp::Equal:        return "==";
        case BinaryOp::NotEqual:     return "!=";
        case BinaryOp::Less:         return "<";
        case BinaryOp::Greater:      return ">";
        case BinaryOp::LessEqual:    return "<=";
        case BinaryOp::GreaterEqual: return ">=";
        case BinaryOp::LogicalAnd:   return "&&";
        case BinaryOp::LogicalOr:    return "||";
        case BinaryOp::BitwiseAnd:   return "&";
        case BinaryOp::BitwiseOr:    return "|";
        case BinaryOp::BitwiseXor:   return "^";
        case BinaryOp::ShiftLeft:    return "<<";
        case BinaryOp::ShiftRight:   return ">>";
    }
    return "?";
}

const char* unaryOpToString(UnaryOp op) {
    switch (op) {
        case UnaryOp::Negate:     return "-";
        case UnaryOp::LogicalNot: return "!";
        case UnaryOp::BitwiseNot: return "~";
        case UnaryOp::PreInc:     return "++";
        case UnaryOp::PreDec:     return "--";
        case UnaryOp::PostInc:    return "++";
        case UnaryOp::PostDec:    return "--";
    }
    return "?";
}

} // namespace compiler
