#pragma once
#include "NeutronStar.h"

class Magnetar : public NeutronStar {
public:
    Magnetar(double mass, const VectorND& position, const VectorND& velocity);
    Appearance appearance() const override;
    const char* typeName() const override;
    std::unique_ptr<CelestialBody> clone() const override;
};
