
#pragma once

#include "Expression.h"
#include <string>

class ExpressionFactory {
public:
    static ExpressionPtr createNumber(double value);

    static ExpressionPtr createVariable();

    static ExpressionPtr createUnary(
        char operation,
        ExpressionPtr value
    );

    static ExpressionPtr createBinary(
        char operation,
        ExpressionPtr left,
        ExpressionPtr right
    );

    static ExpressionPtr createFunction(
        const std::string& name,
        ExpressionPtr argument
    );
};
