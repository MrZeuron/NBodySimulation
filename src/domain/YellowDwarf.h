#pragma once
#include "Star.h"

class YellowDwarf : public Star {
public:
    YellowDwarf(double m, const VectorND& p, const VectorND& v)
        : Star(m, p, v, 1.2, 1.0, 5800.0) {
    }

    Appearance appearance() const override {
        Appearance res = Star::appearance();
        res.sym = 'Y';
        return res;
    }
    const char* typeName() const override { return "YellowDwarf"; }
    std::unique_ptr<CelestialBody> clone() const override {
        return std::make_unique<YellowDwarf>(*this);
    }
};
