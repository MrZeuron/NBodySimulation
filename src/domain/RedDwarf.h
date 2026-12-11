#pragma once
#include "Star.h"

class RedDwarf : public Star {
public:
    RedDwarf(double m, const VectorND& p, const VectorND& v);
    Appearance appearance() const override;
    const char* typeName() const override;
    std::unique_ptr<CelestialBody> clone() const override;
};
