#pragma once
#include "CelestialBody.h"

class DwarfPlanet : public CelestialBody {
public:
    DwarfPlanet(double m, const VectorND& p, const VectorND& v);
    Appearance appearance() const override;
    const char* typeName() const override;
    std::unique_ptr<CelestialBody> clone() const override;
};
