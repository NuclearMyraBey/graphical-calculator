
#include "Parser.h"
#include "../core/ExpressionFactory.h"

#include <cctype>
#include <stdexcept>
#include <string>

void Parser::skipSpaces() {
    while (position < source.size() &&
        std::isspace(static_cast<unsigned char>(source[position]))) {
        ++position;
    }
}

bool Parser::accept(char symbol) {
    skipSpaces();

    if (position >= source.size() || source[position] != symbol) {
        return false;
    }

    ++position;
    return true;
}

std::string Parser::readName() {
    skipSpaces();

    std::size_t start = position;

    while (position < source.size() &&
        std::isalpha(static_cast<unsigned char>(source[position]))) {
        ++position;
    }

    return source.substr(start, position - start);
}

std::shared_ptr<const Expression> Parser::parse(
    const std::string& input) const {
    Parser parser = *this;
    parser.source = input;
    parser.position = 0;

    auto result = parser.parseAddition();
    parser.skipSpaces();

    if (parser.position != parser.source.size()) {
        throw std::runtime_error("Лишние символы в выражении");
    }

    return result;
}

std::shared_ptr<const Expression> Parser::parseAddition() {
    auto result = parseMultiplication();

    while (true) {
        if (accept('+')) {
            result = ExpressionFactory::createBinary(
                '+', result, parseMultiplication());
        }
        else if (accept('-')) {
            result = ExpressionFactory::createBinary(
                '-', result, parseMultiplication());
        }
        else {
            return result;
        }
    }
}

std::shared_ptr<const Expression> Parser::parseMultiplication() {
    auto result = parsePower();

    while (true) {
        if (accept('*')) {
            result = ExpressionFactory::createBinary(
                '*', result, parsePower());
        }
        else if (accept('/')) {
            result = ExpressionFactory::createBinary(
                '/', result, parsePower());
        }
        else {
            return result;
        }
    }
}

std::shared_ptr<const Expression> Parser::parsePower() {
    auto result = parseUnary();

    if (accept('^')) {
        result = ExpressionFactory::createBinary(
            '^', result, parsePower());
    }

    return result;
}

std::shared_ptr<const Expression> Parser::parseUnary() {
    if (accept('+')) return parseUnary();

    if (accept('-')) {
        return ExpressionFactory::createUnary('-', parseUnary());
    }

    return parsePrimary();
}

std::shared_ptr<const Expression> Parser::parsePrimary() {
    skipSpaces();

    if (accept('(')) {
        auto result = parseAddition();

        if (!accept(')')) {
            throw std::runtime_error("Не хватает закрывающей скобки");
        }

        return result;
    }

    if (position < source.size() &&
        (std::isdigit(static_cast<unsigned char>(source[position])) ||
            source[position] == '.')) {
        std::size_t used = 0;
        double value = std::stod(source.substr(position), &used);
        position += used;

        return ExpressionFactory::createNumber(value);
    }

    std::string name = readName();

    if (name == "x") return ExpressionFactory::createVariable();
    if (name == "pi") return ExpressionFactory::createNumber(3.141592653589793);
    if (name == "e") return ExpressionFactory::createNumber(2.718281828459045);

    if (name.empty() || !accept('(')) {
        throw std::runtime_error("Неизвестное выражение");
    }

    auto argument = parseAddition();

    if (!accept(')')) {
        throw std::runtime_error("Не хватает закрывающей скобки");
    }

    return ExpressionFactory::createFunction(name, argument);
}
