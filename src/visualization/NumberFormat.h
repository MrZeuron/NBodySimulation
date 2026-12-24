#pragma once

#include <cmath>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <string>

namespace DisplayUnits {
    // Условная масса 1.0 в модели соответствует массе Солнца.
    constexpr double tonnesPerMassUnit = 1.98847e27;
    // Масштабы согласованы с G = 0,2 и гравитационной постоянной СИ.
    constexpr double metersPerLengthUnit = 1.0e9;
    constexpr double secondsPerTimeUnit = 1227.5879434011147;
    constexpr double metersPerSecondPerSpeedUnit = metersPerLengthUnit / secondsPerTimeUnit;
    constexpr double kilometersPerLengthUnit = 1.0e6;
    inline double speedUnit(bool kilometersPerHour) {
        return metersPerSecondPerSpeedUnit * (kilometersPerHour ? 3.6 : 1.0);
    }

    inline double speedValue(double sceneSpeed, bool kilometersPerHour) {
        double val = sceneSpeed * metersPerSecondPerSpeedUnit;
        return kilometersPerHour ? val * 3.6 : val;
    }
}

// Для полей ввода сохраняем больше цифр, чем для коротких подписей.
inline std::string editableNumber(double val) {
    const char* names[] = {"", "тыс.", "млн", "млрд", "трлн", "квадрлн", "квинтлн",
                          "секстлн", "септлн", "октлн", "нонилн", "децлн"};
    int ix = 0;
    while (std::abs(val) >= 1000 && ix < 11) { val /= 1000; ++ix; }
    std::ostringstream s;
    s << std::fixed << std::setprecision(12) << val;
    std::string res = s.str();
    while (res.back() == '0') res.pop_back();
    if (res.back() == '.') res.pop_back();
    if (ix > 0) res += std::string(" ") + names[ix];
    return res;
}

inline std::string readableNumber(double val) {
    if (!std::isfinite(val)) return "нет данных";
    if (val == 0.0) return "0";

    const char* suffixes[] = {
        "", "тыс.", "млн", "млрд", "трлн", "квадрлн", "квинтлн",
        "секстлн", "септлн", "октлн", "нонилн", "децлн"
    };
    int suf = 0;
    double scd = std::abs(val);
    while (scd >= 1000.0 && suf < 11) {
        scd /= 1000.0;
        ++suf;
    }
    int dec = 2;
    if (scd < 1.0) {
        dec = 0;
        double sig = scd;
        while (sig < 1.0 && dec < 10) {
            sig *= 10.0;
            ++dec;
        }
        dec += 2;
        if (dec > 12) dec = 12;
        if (scd < 0.000000000001) return "< 0,000000000001";
    }
    if (scd >= 999.995 && suf < 11) {
        scd /= 1000.0;
        ++suf;
    }
    std::ostringstream stream;
    if (val < 0.0) stream << '-';
    stream << std::fixed << std::setprecision(dec) << scd;
    std::string res = stream.str();
    while (res.find('.') != std::string::npos && res.back() == '0') res.pop_back();
    if (!res.empty() && res.back() == '.') res.pop_back();
    for (char& ch : res) {
        if (ch == '.') ch = ',';
    }
    if (suf > 0) res += std::string(" ") + suffixes[suf];
    return res;
}

inline double parseReadableNumber(std::string inp) {
    for (char& ch : inp) {
        if (ch == ',') ch = '.';
    }
    std::size_t u = 0;
    double val = std::stod(inp, &u);
    std::string suf = inp.substr(u);
    std::size_t st = suf.find_first_not_of(' ');
    if (st == std::string::npos) suf.clear();
    else suf = suf.substr(st, suf.find_last_not_of(' ') - st + 1);
    const char* names[] = {
        "", "тыс.", "млн", "млрд", "трлн", "квадрлн", "квинтлн",
        "секстлн", "септлн", "октлн", "нонилн", "децлн"
    };
    int mul = -1;
    for (int i = 0; i < 12; ++i) {
        if (suf == names[i]) mul = i;
    }
    if (mul < 0) throw std::invalid_argument("Неизвестное сокращение числа");
    for (int i = 0; i < mul; ++i) val *= 1000.0;
    if (!std::isfinite(val)) throw std::out_of_range("Число слишком велико");
    return val;
}
