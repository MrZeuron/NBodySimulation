#pragma once
#include "Star.h"

class RedGiant : public Star {
public:
    RedGiant(double m, const VectorND& p, const VectorND& v)
        : Star(m, p, v, 2.1, 4.0, 3500.0) {
    }

    Appearance appearance() const override {
        Appearance res = Star::appearance();
        res.sym = 'R';
        return res;
    }
    const char* typeName() const override { return "RedGiant"; }
    std::unique_ptr<CelestialBody> clone() const override {
        return std::make_unique<RedGiant>(*this);
    }
};
