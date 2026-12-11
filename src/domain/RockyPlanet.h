#pragma once
#include "Planet.h"

class RockyPlanet : public Planet {
public:
    RockyPlanet(double m, const VectorND& p, const VectorND& v);
    Appearance appearance() const override;
    const char* typeName() const override;
    std::unique_ptr<CelestialBody> clone() const override;
};
