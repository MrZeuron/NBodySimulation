#pragma once
#include "Star.h"

class RedDwarf : public Star {
public:
    RedDwarf(double m, const VectorND& p, const VectorND& v)
        : Star(m, p, v, 0.5, 0.3, 3200.0) {
    }

    Appearance appearance() const override {
        Appearance res = Star::appearance();
        res.sym = 'd';
        return res;
    }
    const char* typeName() const override { return "RedDwarf"; }
    std::unique_ptr<CelestialBody> clone() const override {
        return std::make_unique<RedDwarf>(*this);
    }
};
