#pragma once
#include "CelestialBody.h"

class StellarRemnant : public CelestialBody {
public:
    StellarRemnant(double m, const VectorND& p, const VectorND& v);
    Appearance appearance() const override;
    const char* typeName() const override;
    std::unique_ptr<CelestialBody> clone() const override;
};
