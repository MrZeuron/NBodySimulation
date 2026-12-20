#pragma once

#include "CelestialBody.h"

struct BodyOption {
    const char* n;
    int g;
    double m;
    BodyColor col;
};

int bodyGroupCount();
const char* bodyGroupName(int g);
int bodyTypeCount();
const BodyOption& bodyOption(int k);
int bodyCountInGroup(int g);
int bodyTypeInGroup(int g, int sl);
int bodyTypeOf(const CelestialBody& b, int fallback = 7);
std::unique_ptr<CelestialBody> createBody(int k, const VectorND& p);
std::unique_ptr<CelestialBody> mergeBodies(const CelestialBody& first,
                                           const CelestialBody& second);
