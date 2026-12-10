#pragma once
#include "SmallBody.h"

class Asteroid : public SmallBody {
public:
    Asteroid(double mass, const VectorND& position, const VectorND& velocity);
    Appearance appearance() const override;
    const char* typeName() const override;
    std::unique_ptr<CelestialBody> clone() const override;
};
