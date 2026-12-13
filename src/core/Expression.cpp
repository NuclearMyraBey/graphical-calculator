
#include "Expression.h"

#include <cmath>
#include <cctype>
#include <stdexcept>
#include <utility>

namespace {

    class NumberExpression final : public Expression {
    public:
        explicit NumberExpression(double value) : value_(value) {}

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
            const double value = value_->calculate(x);
            return operation_ == '-' ? -value : value;
        }

    private:
        char operation_;
        ExpressionPtr value_;
    };

    class BinaryExpression final : public Expression {
    public:
        BinaryExpression(char operation, ExpressionPtr left, ExpressionPtr right)
            : operation_(operation), left_(std::move(left)), right_(std::move(right)) {
        }

        double calculate(double x) const override {
            const double left = left_->calculate(x);
            const double right = right_->calculate(x);

            switch (operation_) {
            case '+': return left + right;
            case '-': return left - right;
            case '*': return left * right;
            case '/':
                if (right == 0.0) return NAN;
                return left / right;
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
            : name_(std::move(name)), argument_(std::move(argument)) {
        }

        double calculate(double x) const override {
            const double value = argument_->calculate(x);

            if (name_ == "sin") return std::sin(value);
            if (name_ == "cos") return std::cos(value);
            if (name_ == "tan") return std::tan(value);
            if (name_ == "sqrt") return value < 0.0 ? NAN : std::sqrt(value);
            if (name_ == "abs") return std::abs(value);
            if (name_ == "log" || name_ == "ln")
                return value <= 0.0 ? NAN : std::log(value);
            if (name_ == "exp") return std::exp(value);

            return NAN;
        }

    private:
        std::string name_;
        ExpressionPtr argument_;
    };

    class ExpressionFactory {
    public:
        static ExpressionPtr number(double value) {
            return std::make_shared<NumberExpression>(value);
        }

        static ExpressionPtr variable() {
            return std::make_shared<VariableExpression>();
        }

        static ExpressionPtr unary(char operation, ExpressionPtr value) {
            return std::make_shared<UnaryExpression>(operation, std::move(value));
        }

        static ExpressionPtr binary(char operation, ExpressionPtr left, ExpressionPtr right) {
            return std::make_shared<BinaryExpression>(
                operation, std::move(left), std::move(right)
            );
        }

        static ExpressionPtr function(const std::string& name, ExpressionPtr argument) {
            return std::make_shared<FunctionExpression>(name, std::move(argument));
        }
    };

    class Parser {
    public:
        explicit Parser(const std::string& source) : source_(source) {}

        ExpressionPtr parse() {
            auto result = parseAddition();
            skipSpaces();

            if (position_ != source_.size()) {
                throw std::runtime_error("Лишние символы в выражении");
            }

            return result;
        }

    private:
        const std::string& source_;
        std::size_t position_ = 0;

        void skipSpaces() {
            while (position_ < source_.size() &&
                std::isspace(static_cast<unsigned char>(source_[position_]))) {
                ++position_;
            }
        }

        bool accept(char symbol) {
            skipSpaces();

            if (position_ >= source_.size() || source_[position_] != symbol) {
                return false;
            }

            ++position_;
            return true;
        }

        ExpressionPtr parseAddition() {
            auto result = parseMultiplication();

            while (true) {
                if (accept('+')) {
                    result = ExpressionFactory::binary('+', result, parseMultiplication());
                }
                else if (accept('-')) {
                    result = ExpressionFactory::binary('-', result, parseMultiplication());
                }
                else {
                    return result;
                }
            }
        }

        ExpressionPtr parseMultiplication() {
            auto result = parsePower();

            while (true) {
                if (accept('*')) {
                    result = ExpressionFactory::binary('*', result, parsePower());
                }
                else if (accept('/')) {
                    result = ExpressionFactory::binary('/', result, parsePower());
                }
                else {
                    return result;
                }
            }
        }

        ExpressionPtr parsePower() {
            auto result = parseUnary();

            if (accept('^')) {
                result = ExpressionFactory::binary('^', result, parsePower());
            }

            return result;
        }

        ExpressionPtr parseUnary() {
            if (accept('+')) return parseUnary();

            if (accept('-')) {
                return ExpressionFactory::unary('-', parseUnary());
            }

            return parsePrimary();
        }

        std::string readName() {
            skipSpaces();
            const std::size_t start = position_;

            while (position_ < source_.size() &&
                std::isalpha(static_cast<unsigned char>(source_[position_]))) {
                ++position_;
            }

            return source_.substr(start, position_ - start);
        }

        ExpressionPtr parsePrimary() {
            skipSpaces();

            if (accept('(')) {
                auto result = parseAddition();

                if (!accept(')')) {
                    throw std::runtime_error("Не хватает закрывающей скобки");
                }

                return result;
            }

            if (position_ < source_.size() &&
                (std::isdigit(static_cast<unsigned char>(source_[position_])) ||
                    source_[position_] == '.')) {
                std::size_t used = 0;
                const double value = std::stod(source_.substr(position_), &used);
                position_ += used;
                return ExpressionFactory::number(value);
            }

            const std::string name = readName();

            if (name == "x") return ExpressionFactory::variable();
            if (name == "pi") return ExpressionFactory::number(3.14159265358979323846);
            if (name == "e") return ExpressionFactory::number(2.71828182845904523536);

            if (name.empty()) {
                throw std::runtime_error("Ожидалось число, переменная или функция");
            }

            if (!accept('(')) {
                throw std::runtime_error("Неизвестная переменная: " + name);
            }

            auto argument = parseAddition();

            if (!accept(')')) {
                throw std::runtime_error("Не хватает закрывающей скобки");
            }

            if (name != "sin" && name != "cos" && name != "tan" &&
                name != "sqrt" && name != "abs" && name != "log" &&
                name != "ln" && name != "exp") {
                throw std::runtime_error("Неизвестная функция: " + name);
            }

            return ExpressionFactory::function(name, argument);
        }
    };

}

ExpressionPtr ExpressionParser::parse(const std::string& source) const {
    return Parser(source).parse();
}

double calculate(const std::string& source, double x) {
    try {
        return ExpressionParser().parse(source)->calculate(x);
    }
    catch (...) {
        return NAN;
    }
}
