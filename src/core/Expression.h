
#pragma once

#include <memory>
#include <string>

class Expression {
public:
    virtual ~Expression() = default;
    virtual double calculate(double x) const = 0;
};

using ExpressionPtr = std::shared_ptr<const Expression>;

class ExpressionParser {
public:
    ExpressionPtr parse(const std::string& source) const;
};

double calculate(const std::string& source, double x);
