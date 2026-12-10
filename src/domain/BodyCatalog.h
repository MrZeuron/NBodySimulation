#pragma once

#include "CelestialBody.h"

struct BodyOption {
    const char* name;
    int group;
    double mass;
    BodyColor color;
};

int bodyGroupCount();
const char* bodyGroupName(int group);
int bodyTypeCount();
const BodyOption& bodyOption(int kind);
int bodyCountInGroup(int group);
int bodyTypeInGroup(int group, int slot);
std::unique_ptr<CelestialBody> createBody(int kind, const VectorND& position);
std::unique_ptr<CelestialBody> mergeBodies(const CelestialBody& first,
                                           const CelestialBody& second);
