#include "Calculator.h"
#include <cmath>
#include <cstdlib>
#include <stdexcept>

namespace {
class Parser {
    const std::string& s;
    std::size_t ix = 0;
    int depth = 0;
    void space() { while (ix < s.size() && s[ix] == ' ') ++ix; }
    bool take(char ch) {
        space();
        if (ix == s.size() || s[ix] != ch) return false;
        ++ix;
        return true;
    }
    double atom() {
        if (++depth > 64) throw std::invalid_argument("Слишком глубокие скобки");
        double val;
        if (take('(')) {
            val = sum();
            if (!take(')')) throw std::invalid_argument("Закройте скобку");
        } else {
            space();
            std::size_t start = ix;
            while (ix < s.size() && s[ix] >= 'a' && s[ix] <= 'z') ++ix;
            std::string name = s.substr(start, ix - start);
            if (name == "pi") val = std::acos(-1.0);
            else if (!name.empty()) {
                if (!take('(')) throw std::invalid_argument("После функции нужны скобки");
                double arg = sum();
                if (!take(')')) throw std::invalid_argument("Закройте скобку функции");
                if (name == "sqrt") val = std::sqrt(arg);
                else if (name == "sin") val = std::sin(arg);
                else if (name == "cos") val = std::cos(arg);
                else if (name == "abs") val = std::abs(arg);
                else throw std::invalid_argument("Неизвестная функция");
            } else {
                char* end = nullptr;
                val = std::strtod(s.c_str() + ix, &end);
                if (end == s.c_str() + ix) throw std::invalid_argument("Ожидается число");
                ix = static_cast<std::size_t>(end - s.c_str());
            }
        }
        --depth;
        return val;
    }
    double power() {
        double val = atom();
        if (take('^')) val = std::pow(val, unary());
        return val;
    }
    double unary() {
        if (++depth > 64) throw std::invalid_argument("Слишком сложное выражение");
        double val = take('+') ? unary() : take('-') ? -unary() : power();
        --depth;
        return val;
    }
    double product() {
        double val = unary();
        while (true) {
            if (take('*')) val *= unary();
            else if (take('/')) {
                double d = unary();
                if (d == 0) throw std::invalid_argument("Деление на ноль");
                val /= d;
            } else return val;
        }
    }
    double sum() {
        double val = product();
        while (true) {
            if (take('+')) val += product();
            else if (take('-')) val -= product();
            else return val;
        }
    }
public:
    explicit Parser(const std::string& text) : s(text) {}
    double run() {
        double val = sum();
        space();
        if (ix != s.size() || !std::isfinite(val)) {
            throw std::invalid_argument("Проверьте выражение и область значений");
        }
        return val;
    }
};
}

double calculate(const std::string& expression) {
    if (expression.size() > 512) throw std::invalid_argument("Выражение слишком длинное");
    std::string s = expression;
    for (char& ch : s) if (ch == ',') ch = '.';
    return Parser(s).run();
}
