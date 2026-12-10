#pragma once
#include "StellarRemnant.h"

class NeutronStar : public StellarRemnant {
public:
    NeutronStar(double m, const VectorND& p, const VectorND& v);
    Appearance appearance() const override;
    const char* typeName() const override;
    std::unique_ptr<CelestialBody> clone() const override;
};
