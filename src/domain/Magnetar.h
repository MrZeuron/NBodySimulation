#pragma once
#include "NeutronStar.h"

class Magnetar : public NeutronStar {
public:
    using NeutronStar::NeutronStar;

    Appearance appearance() const override {
        return {'M', {225, 145, 245}, 0.18, 1.5};
    }
    const char* typeName() const override { return "Magnetar"; }
    std::unique_ptr<CelestialBody> clone() const override {
        return std::make_unique<Magnetar>(*this);
    }
};
