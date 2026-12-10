#pragma once
#include "CelestialBody.h"

class SmallBody : public CelestialBody {
public:
    SmallBody(double mass, const VectorND& position, const VectorND& velocity);
    Appearance appearance() const override;
    const char* typeName() const override;
    std::unique_ptr<CelestialBody> clone() const override;
};
