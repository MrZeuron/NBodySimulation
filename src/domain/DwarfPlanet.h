#pragma once
#include "CelestialBody.h"

class DwarfPlanet : public CelestialBody {
public:
    DwarfPlanet(double mass, const VectorND& position, const VectorND& velocity);
    Appearance appearance() const override;
    const char* typeName() const override;
    std::unique_ptr<CelestialBody> clone() const override;
};
