
#pragma once

#include "../core/Expression.h"
#include <memory>
#include <string>

class Parser {
public:
    std::shared_ptr<const Expression> parse(const std::string& source) const;

private:
    std::string source;
    std::size_t position = 0;

    void skipSpaces();
    bool accept(char symbol);
    std::string readName();

    std::shared_ptr<const Expression> parseAddition();
    std::shared_ptr<const Expression> parseMultiplication();
    std::shared_ptr<const Expression> parsePower();
    std::shared_ptr<const Expression> parseUnary();
    std::shared_ptr<const Expression> parsePrimary();
};
