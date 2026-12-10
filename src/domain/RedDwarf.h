#pragma once
#include "Star.h"

class RedDwarf : public Star {
public:
    RedDwarf(double mass, const VectorND& position, const VectorND& velocity);
    Appearance appearance() const override;
    const char* typeName() const override;
    std::unique_ptr<CelestialBody> clone() const override;
};
