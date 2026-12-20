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

const char* bodyGroupName(int g) {
    if (g < 0 || g >= bodyGroupCount()) {
        throw std::out_of_range("Body group is out of range");
    }
    return groupNames[g];
}

int bodyTypeCount() {
    return sizeof(options) / sizeof(options[0]);
}

const BodyOption& bodyOption(int k) {
    if (k < 0 || k >= bodyTypeCount()) {
        throw std::out_of_range("Body type is out of range");
    }
    return options[k];
}

int bodyCountInGroup(int g) {
    bodyGroupName(g);
    int count = 0;
    for (int k = 0; k < bodyTypeCount(); ++k) {
        if (options[k].g == g) ++count;
    }
    return count;
}

int bodyTypeInGroup(int g, int sl) {
    bodyGroupName(g);
    if (sl < 0) return -1;
    for (int k = 0; k < bodyTypeCount(); ++k) {
        if (options[k].g == g) {
            if (sl == 0) return k;
            --sl;
        }
    }
    return -1;
}

std::unique_ptr<CelestialBody> createBody(int k, const VectorND& p) {
    const BodyOption& option = bodyOption(k);
    VectorND v(p.dimension());
    switch (k) {
    case 0: return std::make_unique<RockyPlanet>(option.m, p, v);
    case 1: return std::make_unique<GasGiant>(option.m, p, v);
    case 2: return std::make_unique<IceGiant>(option.m, p, v);
    case 3: return std::make_unique<RedDwarf>(option.m, p, v);
    case 4: return std::make_unique<YellowDwarf>(option.m, p, v);
    case 5: return std::make_unique<RedGiant>(option.m, p, v);
    case 6: return std::make_unique<Supergiant>(option.m, p, v);
    case 7: return std::make_unique<Asteroid>(option.m, p, v);
    case 8: return std::make_unique<Comet>(option.m, p, v);
    case 9: return std::make_unique<Meteoroid>(option.m, p, v);
    case 10: return std::make_unique<WhiteDwarf>(option.m, p, v);
    case 11: return std::make_unique<NeutronStar>(option.m, p, v);
    case 12: return std::make_unique<Pulsar>(option.m, p, v);
    case 13: return std::make_unique<Magnetar>(option.m, p, v);
    case 14: return std::make_unique<BlackHole>(option.m, p, v);
    case 15: return std::make_unique<Moon>(option.m, p, v);
    case 16: return std::make_unique<DwarfPlanet>(option.m, p, v);
    case 17: return std::make_unique<BrownDwarf>(option.m, p, v);
    default: throw std::out_of_range("Body type is out of range");
    }
}

int bodyTypeOf(const CelestialBody& b, int fallback) {
    static const char* typeNames[] = {
        "RockyPlanet", "GasGiant", "IceGiant", "RedDwarf", "YellowDwarf",
        "RedGiant", "Supergiant", "Asteroid", "Comet", "Meteoroid",
        "WhiteDwarf", "NeutronStar", "Pulsar", "Magnetar", "BlackHole",
        "Moon", "DwarfPlanet", "BrownDwarf"
    };
    for (int k = 0; k < bodyTypeCount(); ++k) {
        if (b.typeName() == std::string(typeNames[k])) return k;
    }
    return fallback;
}

std::unique_ptr<CelestialBody> mergeBodies(const CelestialBody& first,
                                           const CelestialBody& second) {
    double m = first.mass() + second.mass();
    if (!std::isfinite(m)) throw std::overflow_error("Merged mass is not finite");
    VectorND p = (first.position() * first.mass() +
                         second.position() * second.mass()) * (1.0 / m);
    VectorND v = (first.velocity() * first.mass() +
                         second.velocity() * second.mass()) * (1.0 / m);

    // Условные пороги для игровой модели, а не модель эволюции звёзд.
    std::string firstType = first.typeName();
    std::string secondType = second.typeName();
    const CelestialBody& larger = first.mass() >= second.mass() ? first : second;
    double largerMass = larger.mass();
    int k = bodyTypeOf(larger);
    if (firstType == "BlackHole" || secondType == "BlackHole" || m >= 10.0) {
        k = 14;
    } else if (firstType == "NeutronStar" || firstType == "Pulsar" ||
               firstType == "Magnetar" || secondType == "NeutronStar" ||
               secondType == "Pulsar" || secondType == "Magnetar") {
        if (m >= 2.5) k = 14;
        else if (firstType == "NeutronStar" || firstType == "Pulsar" ||
                 firstType == "Magnetar") k = bodyTypeOf(first);
        else k = bodyTypeOf(second);
    } else if (firstType == "WhiteDwarf" || secondType == "WhiteDwarf") {
        k = m >= 1.4 ? 11 : 10;
    } else if (m >= 3.0 && largerMass < 3.0) {
        k = 6;
    } else if (m >= 1.2 && largerMass < 1.2) {
        k = 5;
    } else if (m >= 0.5 && largerMass < 0.5) {
        k = 4;
    } else if (m >= 0.08 && largerMass < 0.08) {
        k = 3;
    } else if (m >= 0.01 && largerMass < 0.01) {
        k = 17;
    } else if (m >= 0.0003 && largerMass < 0.0003) {
        k = 1;
    } else if (m >= 0.00003 && largerMass < 0.00003) {
        k = 2;
    } else if (m >= 0.000001 && largerMass < 0.000001) {
        k = 0;
    } else if (m >= 0.00000001 && largerMass < 0.00000001) {
        k = 16;
    }
    std::unique_ptr<CelestialBody> res = createBody(k, p);
    res->setMass(m);
    res->setVelocity(v);
    return res;
}
