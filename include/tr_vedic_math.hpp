#pragma once
#include <cstdint>
#include <cstddef>
#include <cmath>
#include <cstring>
#include <cstdio>
#include <cctype>

namespace tr {

class VedicMathEngine {
public:
    struct Result {
        bool ok;
        double value;
        const char* err;
    };

    static bool looks_like_math(const char* s) {
        if (!s) return false;
        bool has_digit = false, has_op = false;
        for (const char* p = s; *p; ++p) {
            if (std::isdigit(static_cast<unsigned char>(*p))) has_digit = true;
            if (*p == '+' || *p == '-' || *p == '*' || *p == '/' || *p == '^' || *p == '(') has_op = true;
        }
        return (has_digit && has_op) ||
               (has_digit && (std::strstr(s, "sqrt(") || std::strstr(s, "log(") || std::strstr(s, "abs(")));
    }

    static Result evaluate(const char* input) {
        if (!input || !*input) return {false, 0.0, "empty"};
        char expr[256];
        size_t ei = 0;
        const char* p = input;
        while (*p) {
            if (std::isdigit(static_cast<unsigned char>(*p)) || *p == '(' ||
                std::strncmp(p, "sqrt(", 5) == 0 || std::strncmp(p, "sin(", 4) == 0 ||
                std::strncmp(p, "cos(", 4) == 0 || std::strncmp(p, "abs(", 4) == 0 ||
                std::strncmp(p, "log(", 4) == 0) break;
            ++p;
        }
        while (*p && ei < sizeof(expr) - 1) {
            char c = *p;
            if (std::isdigit(static_cast<unsigned char>(c)) || c == '.' || c == '+' || c == '-' ||
                c == '*' || c == '/' || c == '^' || c == '(' || c == ')' || c == ' ' ||
                std::isalpha(static_cast<unsigned char>(c))) {
                expr[ei++] = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
                ++p;
            } else break;
        }
        expr[ei] = '\0';
        if (ei == 0) return {false, 0.0, "no expression"};

        Parser parser(expr);
        double val = parser.parse_expr();
        parser.skip_ws();
        if (parser.error) return {false, 0.0, parser.error};
        if (*parser.s != '\0') return {false, 0.0, "trailing garbage"};
        if (std::isnan(val) || std::isinf(val)) return {false, 0.0, "non-finite"};
        return {true, val, nullptr};
    }

    static void format_value(double v, char* out, size_t cap) {
        double rounded = std::round(v);
        if (std::fabs(v - rounded) < 1e-9 && std::fabs(v) < 1e15) {
            std::snprintf(out, cap, "%lld", static_cast<long long>(rounded));
        } else {
            std::snprintf(out, cap, "%.6g", v);
        }
    }

private:
    struct Parser {
        const char* s;
        const char* error;
        explicit Parser(const char* str) : s(str), error(nullptr) {}
        void skip_ws() { while (*s == ' ') ++s; }

        double parse_expr() {
            double v = parse_term();
            while (!error) {
                skip_ws();
                if (*s == '+') { ++s; v += parse_term(); }
                else if (*s == '-') { ++s; v -= parse_term(); }
                else break;
            }
            return v;
        }
        double parse_term() {
            double v = parse_power();
            while (!error) {
                skip_ws();
                if (*s == '*') { ++s; v *= parse_power(); }
                else if (*s == '/') {
                    ++s;
                    double d = parse_power();
                    if (std::fabs(d) < 1e-15) { error = "division by zero"; return 0.0; }
                    v /= d;
                } else break;
            }
            return v;
        }
        double parse_power() {
            double base = parse_unary();
            skip_ws();
            if (!error && *s == '^') { ++s; base = std::pow(base, parse_power()); }
            return base;
        }
        double parse_unary() {
            skip_ws();
            if (*s == '+') { ++s; return parse_unary(); }
            if (*s == '-') { ++s; return -parse_unary(); }
            return parse_primary();
        }
        double parse_primary() {
            skip_ws();
            if (*s == '(') {
                ++s; double v = parse_expr(); skip_ws();
                if (*s == ')') ++s; else error = "missing ')'";
                return v;
            }
            if (std::strncmp(s, "sqrt(", 5) == 0) {
                s += 5; double v = parse_expr(); skip_ws();
                if (*s == ')') ++s; else error = "missing ')'";
                if (v < 0.0) { error = "sqrt of negative"; return 0.0; }
                return std::sqrt(v);
            }
            if (std::strncmp(s, "abs(", 4) == 0) {
                s += 4; double v = parse_expr(); skip_ws();
                if (*s == ')') ++s; else error = "missing ')'";
                return std::fabs(v);
            }
            if (std::strncmp(s, "log(", 4) == 0) {
                s += 4; double v = parse_expr(); skip_ws();
                if (*s == ')') ++s; else error = "missing ')'";
                if (v <= 0.0) { error = "log domain error"; return 0.0; }
                return std::log10(v);
            }
            if (std::strncmp(s, "sin(", 4) == 0) {
                s += 4; double v = parse_expr(); skip_ws();
                if (*s == ')') ++s; else error = "missing ')'";
                return std::sin(v);
            }
            if (std::strncmp(s, "cos(", 4) == 0) {
                s += 4; double v = parse_expr(); skip_ws();
                if (*s == ')') ++s; else error = "missing ')'";
                return std::cos(v);
            }
            if (std::strncmp(s, "pi", 2) == 0) { s += 2; return 3.14159265358979323846; }
            if (!std::isdigit(static_cast<unsigned char>(*s)) && *s != '.') {
                error = "unexpected token"; return 0.0;
            }
            double val = 0.0;
            while (std::isdigit(static_cast<unsigned char>(*s))) { val = val * 10.0 + (*s - '0'); ++s; }
            if (*s == '.') {
                ++s; double frac = 0.1;
                while (std::isdigit(static_cast<unsigned char>(*s))) { val += (*s - '0') * frac; frac *= 0.1; ++s; }
            }
            return val;
        }
    };
};

} // namespace tr
