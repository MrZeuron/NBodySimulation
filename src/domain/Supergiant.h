#pragma once
#include "Star.h"

class Supergiant : public Star {
public:
    Supergiant(double m, const VectorND& p, const VectorND& v)
        : Star(m, p, v, 3.0, 8.0, 4700.0) {
    }

    Appearance appearance() const override {
        Appearance res = Star::appearance();
        res.sym = 'U';
        return res;
    }
    const char* typeName() const override { return "Supergiant"; }
    std::unique_ptr<CelestialBody> clone() const override {
        return std::make_unique<Supergiant>(*this);
    }
};
