#include "BodyCatalog.h"
#include "Asteroid.h"
#include "BlackHole.h"
#include "BrownDwarf.h"
#include "Comet.h"
#include "DwarfPlanet.h"
#include "GasGiant.h"
#include "IceGiant.h"
#include "Magnetar.h"
#include "Meteoroid.h"
#include "Moon.h"
#include "NeutronStar.h"
#include "Pulsar.h"
#include "RedDwarf.h"
#include "RedGiant.h"
#include "RockyPlanet.h"
#include "Supergiant.h"
#include "WhiteDwarf.h"
#include "YellowDwarf.h"
#include <stdexcept>
#include <cmath>
#include <string>

static const char* groupNames[] = {
    "Планеты", "Звёзды", "Малые тела", "Звёздные остатки",
    "Спутники", "Карликовые планеты", "Коричневые карлики"
};

static const BodyOption options[] = {
    {"Каменистая планета", 0, 0.000003, {100, 170, 240}},
    {"Газовый гигант", 0, 0.001, {210, 170, 110}},
    {"Ледяной гигант", 0, 0.00005, {125, 210, 230}},
    {"Красный карлик", 1, 0.2, {255, 100, 50}},
    {"Жёлтый карлик", 1, 1.0, {255, 230, 160}},
    {"Красный гигант", 1, 1.5, {255, 100, 50}},
    {"Сверхгигант", 1, 8.0, {255, 215, 160}},
    {"Астероид", 2, 0.0000000001, {150, 120, 95}},
    {"Комета", 2, 0.000000000000000005, {180, 225, 245}},
    {"Метеороид", 2, 0.0000000000000000000000000000005, {135, 125, 120}},
    {"Белый карлик", 3, 0.6, {225, 240, 255}},
    {"Нейтронная звезда", 3, 1.4, {155, 175, 255}},
    {"Пульсар", 3, 1.4, {120, 210, 255}},
    {"Магнетар", 3, 1.4, {225, 145, 245}},
    {"Чёрная дыра", 3, 8.0, {25, 20, 35}},
    {"Луна", 4, 0.00000004, {160, 160, 170}},
    {"Карликовая планета", 5, 0.00000001, {160, 180, 200}},
    {"Коричневый карлик", 6, 0.05, {170, 95, 65}}
};

int bodyGroupCount() {
    return sizeof(groupNames) / sizeof(groupNames[0]);
}

const char* bodyGroupName(int group) {
    if (group < 0 || group >= bodyGroupCount()) {
        throw std::out_of_range("Body group is out of range");
    }
    return groupNames[group];
}

int bodyTypeCount() {
    return sizeof(options) / sizeof(options[0]);
}

const BodyOption& bodyOption(int kind) {
    if (kind < 0 || kind >= bodyTypeCount()) {
        throw std::out_of_range("Body type is out of range");
    }
    return options[kind];
}

int bodyCountInGroup(int group) {
    bodyGroupName(group);
    int count = 0;
    for (int kind = 0; kind < bodyTypeCount(); ++kind) {
        if (options[kind].group == group) ++count;
    }
    return count;
}

int bodyTypeInGroup(int group, int slot) {
    bodyGroupName(group);
    if (slot < 0) return -1;
    for (int kind = 0; kind < bodyTypeCount(); ++kind) {
        if (options[kind].group == group) {
            if (slot == 0) return kind;
            --slot;
        }
    }
    return -1;
}

std::unique_ptr<CelestialBody> createBody(int kind, const VectorND& position) {
    const BodyOption& option = bodyOption(kind);
    VectorND velocity(position.dimension());
    switch (kind) {
    case 0: return std::make_unique<RockyPlanet>(option.mass, position, velocity);
    case 1: return std::make_unique<GasGiant>(option.mass, position, velocity);
    case 2: return std::make_unique<IceGiant>(option.mass, position, velocity);
    case 3: return std::make_unique<RedDwarf>(option.mass, position, velocity);
    case 4: return std::make_unique<YellowDwarf>(option.mass, position, velocity);
    case 5: return std::make_unique<RedGiant>(option.mass, position, velocity);
    case 6: return std::make_unique<Supergiant>(option.mass, position, velocity);
    case 7: return std::make_unique<Asteroid>(option.mass, position, velocity);
    case 8: return std::make_unique<Comet>(option.mass, position, velocity);
    case 9: return std::make_unique<Meteoroid>(option.mass, position, velocity);
    case 10: return std::make_unique<WhiteDwarf>(option.mass, position, velocity);
    case 11: return std::make_unique<NeutronStar>(option.mass, position, velocity);
    case 12: return std::make_unique<Pulsar>(option.mass, position, velocity);
    case 13: return std::make_unique<Magnetar>(option.mass, position, velocity);
    case 14: return std::make_unique<BlackHole>(option.mass, position, velocity);
    case 15: return std::make_unique<Moon>(option.mass, position, velocity);
    case 16: return std::make_unique<DwarfPlanet>(option.mass, position, velocity);
    case 17: return std::make_unique<BrownDwarf>(option.mass, position, velocity);
    default: throw std::out_of_range("Body type is out of range");
    }
}

static int kindOf(const CelestialBody& body) {
    static const char* typeNames[] = {
        "RockyPlanet", "GasGiant", "IceGiant", "RedDwarf", "YellowDwarf",
        "RedGiant", "Supergiant", "Asteroid", "Comet", "Meteoroid",
        "WhiteDwarf", "NeutronStar", "Pulsar", "Magnetar", "BlackHole",
        "Moon", "DwarfPlanet", "BrownDwarf"
    };
    for (int kind = 0; kind < bodyTypeCount(); ++kind) {
        if (body.typeName() == std::string(typeNames[kind])) return kind;
    }
    return 7;
}

std::unique_ptr<CelestialBody> mergeBodies(const CelestialBody& first,
                                           const CelestialBody& second) {
    double mass = first.mass() + second.mass();
    if (!std::isfinite(mass)) throw std::overflow_error("Merged mass is not finite");
    VectorND position = (first.position() * first.mass() +
                         second.position() * second.mass()) * (1.0 / mass);
    VectorND velocity = (first.velocity() * first.mass() +
                         second.velocity() * second.mass()) * (1.0 / mass);

    // Условные пороги для игровой модели, а не модель эволюции звёзд.
    std::string firstType = first.typeName();
    std::string secondType = second.typeName();
    const CelestialBody& larger = first.mass() >= second.mass() ? first : second;
    double largerMass = larger.mass();
    int kind = kindOf(larger);
    if (firstType == "BlackHole" || secondType == "BlackHole" || mass >= 10.0) {
        kind = 14;
    } else if (firstType == "NeutronStar" || firstType == "Pulsar" ||
               firstType == "Magnetar" || secondType == "NeutronStar" ||
               secondType == "Pulsar" || secondType == "Magnetar") {
        if (mass >= 2.5) kind = 14;
        else if (firstType == "NeutronStar" || firstType == "Pulsar" ||
                 firstType == "Magnetar") kind = kindOf(first);
        else kind = kindOf(second);
    } else if (firstType == "WhiteDwarf" || secondType == "WhiteDwarf") {
        kind = mass >= 1.4 ? 11 : 10;
    } else if (mass >= 3.0 && largerMass < 3.0) {
        kind = 6;
    } else if (mass >= 1.2 && largerMass < 1.2) {
        kind = 5;
    } else if (mass >= 0.5 && largerMass < 0.5) {
        kind = 4;
    } else if (mass >= 0.08 && largerMass < 0.08) {
        kind = 3;
    } else if (mass >= 0.01 && largerMass < 0.01) {
        kind = 17;
    } else if (mass >= 0.0003 && largerMass < 0.0003) {
        kind = 1;
    } else if (mass >= 0.00003 && largerMass < 0.00003) {
        kind = 2;
    } else if (mass >= 0.000001 && largerMass < 0.000001) {
        kind = 0;
    } else if (mass >= 0.00000001 && largerMass < 0.00000001) {
        kind = 16;
    }
    std::unique_ptr<CelestialBody> result = createBody(kind, position);
    result->setMass(mass);
    result->setVelocity(velocity);
    return result;
}
