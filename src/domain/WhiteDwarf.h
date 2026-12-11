#pragma once
#include "StellarRemnant.h"

class WhiteDwarf : public StellarRemnant {
public:
    WhiteDwarf(double m, const VectorND& p, const VectorND& v);
    Appearance appearance() const override;
    const char* typeName() const override;
    std::unique_ptr<CelestialBody> clone() const override;
};
