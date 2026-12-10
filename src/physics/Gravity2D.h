#pragma once

#include "GravityModel.h"

class Gravity2D : public GravityModel {
public:
    explicit Gravity2D(double gc);
    std::size_t dimension() const override;
};
