#pragma once
#include "NeutronStar.h"

class Pulsar : public NeutronStar {
public:
    using NeutronStar::NeutronStar;

    Appearance appearance() const override {
        return {'p', {120, 210, 255}, 0.18, 1.3};
    }
    const char* typeName() const override { return "Pulsar"; }
    std::unique_ptr<CelestialBody> clone() const override {
        return std::make_unique<Pulsar>(*this);
    }
};
