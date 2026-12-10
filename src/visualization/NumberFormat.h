#pragma once

#include <cmath>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <string>

namespace DisplayUnits {
    // Условная масса 1.0 в модели соответствует массе Солнца.
    constexpr double tonnesPerMassUnit = 1.98847e27;
    // Масштаб для подписи скорости; на расчёт движения он не влияет.
    constexpr double metersPerSecondPerSpeedUnit = 1.0e9 / 3600.0;

    inline double speedValue(double sceneSpeed, bool kilometersPerHour) {
        double value = sceneSpeed * metersPerSecondPerSpeedUnit;
        return kilometersPerHour ? value * 3.6 : value;
    }
}

inline std::string readableNumber(double value) {
    if (!std::isfinite(value)) return "нет данных";
    if (value == 0.0) return "0";

    const char* suffixes[] = {
        "", "тыс.", "млн", "млрд", "трлн", "квадрлн", "квинтлн",
        "секстлн", "септлн", "октлн", "нонилн", "децлн"
    };
    int suffix = 0;
    double scaled = std::abs(value);
    while (scaled >= 1000.0 && suffix < 11) {
        scaled /= 1000.0;
        ++suffix;
    }
    int decimals = 2;
    if (scaled < 1.0) {
        decimals = 0;
        double significant = scaled;
        while (significant < 1.0 && decimals < 10) {
            significant *= 10.0;
            ++decimals;
        }
        decimals += 2;
        if (decimals > 12) decimals = 12;
        if (scaled < 0.000000000001) return "< 0,000000000001";
    }
    if (scaled >= 999.995 && suffix < 11) {
        scaled /= 1000.0;
        ++suffix;
    }
    std::ostringstream stream;
    if (value < 0.0) stream << '-';
    stream << std::fixed << std::setprecision(decimals) << scaled;
    std::string result = stream.str();
    while (result.find('.') != std::string::npos && result.back() == '0') result.pop_back();
    if (!result.empty() && result.back() == '.') result.pop_back();
    for (char& character : result) {
        if (character == '.') character = ',';
    }
    if (suffix > 0) result += std::string(" ") + suffixes[suffix];
    return result;
}

inline double parseReadableNumber(std::string input) {
    for (char& character : input) {
        if (character == ',') character = '.';
    }
    std::size_t used = 0;
    double value = std::stod(input, &used);
    std::string suffix = input.substr(used);
    std::size_t start = suffix.find_first_not_of(' ');
    if (start == std::string::npos) suffix.clear();
    else suffix = suffix.substr(start, suffix.find_last_not_of(' ') - start + 1);
    const char* names[] = {
        "", "тыс.", "млн", "млрд", "трлн", "квадрлн", "квинтлн",
        "секстлн", "септлн", "октлн", "нонилн", "децлн"
    };
    int multiplier = -1;
    for (int i = 0; i < 12; ++i) {
        if (suffix == names[i]) multiplier = i;
    }
    if (multiplier < 0) throw std::invalid_argument("Неизвестное сокращение числа");
    for (int i = 0; i < multiplier; ++i) value *= 1000.0;
    if (!std::isfinite(value)) throw std::out_of_range("Число слишком велико");
    return value;
}
