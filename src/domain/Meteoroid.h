#pragma once
#include "SmallBody.h"

class Meteoroid : public SmallBody {
public:
    Meteoroid(double m, const VectorND& p, const VectorND& v);
    Appearance appearance() const override;
    const char* typeName() const override;
    std::unique_ptr<CelestialBody> clone() const override;
};
