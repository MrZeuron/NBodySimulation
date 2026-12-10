#pragma once
#include "NeutronStar.h"

class Pulsar : public NeutronStar {
public:
    Pulsar(double mass, const VectorND& position, const VectorND& velocity);
    Appearance appearance() const override;
    const char* typeName() const override;
    std::unique_ptr<CelestialBody> clone() const override;
};
