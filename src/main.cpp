
#include "parser/Parser.h"

#include <emscripten/bind.h>
#include <limits>
#include <string>

using namespace emscripten;

double evaluateExpression(const std::string& expression, double x) {
    try {
        Parser parser;
        ExpressionPtr parsedExpression = parser.parse(expression);

        return parsedExpression->calculate(x);
    }
    catch (...) {
        return std::numeric_limits<double>::quiet_NaN();
    }
}

EMSCRIPTEN_BINDINGS(graphical_calculator) {
    function("calculate", &evaluateExpression);
}
// 