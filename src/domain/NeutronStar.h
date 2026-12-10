#pragma once
#include "StellarRemnant.h"

class NeutronStar : public StellarRemnant {
public:
    NeutronStar(double mass, const VectorND& position, const VectorND& velocity);
    Appearance appearance() const override;
    const char* typeName() const override;
    std::unique_ptr<CelestialBody> clone() const override;
};
