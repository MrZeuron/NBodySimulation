#pragma once
#include "StellarRemnant.h"

class BlackHole : public StellarRemnant {
public:
    BlackHole(double m, const VectorND& p, const VectorND& v);
    Appearance appearance() const override;
    const char* typeName() const override;
    std::unique_ptr<CelestialBody> clone() const override;
};
