#pragma once
#include "CelestialBody.h"

class Moon : public CelestialBody {
public:
    Moon(double m, const VectorND& p, const VectorND& v);
    Appearance appearance() const override;
    const char* typeName() const override;
    std::unique_ptr<CelestialBody> clone() const override;
};
