
#include "ExpressionFactory.h"

#include <cmath>
#include <utility>

namespace {

    class NumberExpression final : public Expression {
    public:
        explicit NumberExpression(double value)
            : value_(value) {
        }

        double calculate(double) const override {
            return value_;
        }

    private:
        double value_;
    };

    class VariableExpression final : public Expression {
    public:
        double calculate(double x) const override {
            return x;
        }
    };

    class UnaryExpression final : public Expression {
    public:
        UnaryExpression(char operation, ExpressionPtr value)
            : operation_(operation), value_(std::move(value)) {
        }

        double calculate(double x) const override {
            double value = value_->calculate(x);

            if (operation_ == '-') {
                return -value;
            }

            return value;
        }

    private:
        char operation_;
        ExpressionPtr value_;
    };

    class BinaryExpression final : public Expression {
    public:
        BinaryExpression(
            char operation,
            ExpressionPtr left,
            ExpressionPtr right
        )
            : operation_(operation),
            left_(std::move(left)),
            right_(std::move(right)) {
        }

        double calculate(double x) const override {
            double left = left_->calculate(x);
            double right = right_->calculate(x);

            switch (operation_) {
            case '+': return left + right;
            case '-': return left - right;
            case '*': return left * right;
            case '/': return right == 0.0 ? NAN : left / right;
            case '^': return std::pow(left, right);
            default: return NAN;
            }
        }

    private:
        char operation_;
        ExpressionPtr left_;
        ExpressionPtr right_;
    };

    class FunctionExpression final : public Expression {
    public:
        FunctionExpression(std::string name, ExpressionPtr argument)
            : name_(std::move(name)),
            argument_(std::move(argument)) {
        }

        double calculate(double x) const override {
            double value = argument_->calculate(x);

            if (name_ == "sin") return std::sin(value);
            if (name_ == "cos") return std::cos(value);
            if (name_ == "tan") return std::tan(value);
            if (name_ == "sqrt") return value < 0 ? NAN : std::sqrt(value);
            if (name_ == "abs") return std::abs(value);
            if (name_ == "log" || name_ == "ln")
                return value <= 0 ? NAN : std::log(value);
            if (name_ == "exp") return std::exp(value);

            return NAN;
        }

    private:
        std::string name_;
        ExpressionPtr argument_;
    };

}

ExpressionPtr ExpressionFactory::createNumber(double value) {
    return std::make_shared<NumberExpression>(value);
}

ExpressionPtr ExpressionFactory::createVariable() {
    return std::make_shared<VariableExpression>();
}

ExpressionPtr ExpressionFactory::createUnary(
    char operation,
    ExpressionPtr value
) {
    return std::make_shared<UnaryExpression>(
        operation,
        std::move(value)
    );
}

ExpressionPtr ExpressionFactory::createBinary(
    char operation,
    ExpressionPtr left,
    ExpressionPtr right
) {
    return std::make_shared<BinaryExpression>(
        operation,
        std::move(left),
        std::move(right)
    );
}

ExpressionPtr ExpressionFactory::createFunction(
    const std::string& name,
    ExpressionPtr argument
) {
    return std::make_shared<FunctionExpression>(
        name,
        std::move(argument)
    );
}
