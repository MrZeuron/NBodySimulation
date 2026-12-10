#pragma once
#include "Planet.h"

class GasGiant : public Planet {
public:
    GasGiant(double m, const VectorND& p, const VectorND& v);
    Appearance appearance() const override;
    const char* typeName() const override;
    std::unique_ptr<CelestialBody> clone() const override;
};
