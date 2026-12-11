#pragma once
#include "Star.h"

class YellowDwarf : public Star {
public:
    YellowDwarf(double m, const VectorND& p, const VectorND& v);
    Appearance appearance() const override;
    const char* typeName() const override;
    std::unique_ptr<CelestialBody> clone() const override;
};
