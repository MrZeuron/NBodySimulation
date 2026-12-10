#pragma once
#include "StellarRemnant.h"

class WhiteDwarf : public StellarRemnant {
public:
    WhiteDwarf(double mass, const VectorND& position, const VectorND& velocity);
    Appearance appearance() const override;
    const char* typeName() const override;
    std::unique_ptr<CelestialBody> clone() const override;
};
