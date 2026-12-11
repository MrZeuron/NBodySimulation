#pragma once
#include "NeutronStar.h"

class Pulsar : public NeutronStar {
public:
    Pulsar(double m, const VectorND& p, const VectorND& v);
    Appearance appearance() const override;
    const char* typeName() const override;
    std::unique_ptr<CelestialBody> clone() const override;
};
