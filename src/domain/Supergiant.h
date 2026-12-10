#pragma once
#include "Star.h"

class Supergiant : public Star {
public:
    Supergiant(double mass, const VectorND& position, const VectorND& velocity);
    Appearance appearance() const override;
    const char* typeName() const override;
    std::unique_ptr<CelestialBody> clone() const override;
};
