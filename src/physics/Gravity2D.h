#pragma once

#include "GravityModel.h"

class Gravity2D : public GravityModel {
public:
    explicit Gravity2D(double gravitationalConstant);
    std::size_t dimension() const override;
};
