#include "CelestialBody.h"

#include <cmath>
#include <stdexcept>

// Создаёт тело и сразу проверяет все физические и геометрические данные.
CelestialBody::CelestialBody(double m,
                             const VectorND& p,
                             const VectorND& v)
    : m1(m),
      p1(p),
      v1(v) {
    requireValidMass(m);
    requireFinite(p);
    requireFinite(v);

    if (p.dimension() != v.dimension()) {
        throw std::invalid_argument("Position and velocity dimensions do not match");
    }
}

CelestialBody::~CelestialBody() {
}

std::unique_ptr<CelestialBody> CelestialBody::clone() const {
    return std::make_unique<CelestialBody>(*this);
}

Appearance CelestialBody::appearance() const {
    return Appearance();
}

const char* CelestialBody::typeName() const {
    return "Body";
}

const std::string& CelestialBody::name() const {
    return n1;
}

void CelestialBody::setName(const std::string& n) {
    if (n.size() > 40) {
        throw std::invalid_argument("Body name must be short and contain no terminal controls");
    }
    for (std::size_t i = 0; i < n.size(); ++i) {
        unsigned char ch = static_cast<unsigned char>(n[i]);
        if (ch < 32 || ch == 127) {
            throw std::invalid_argument("Body name contains a control character");
        }
    }
    n1 = n;
}

// Геттеры читают состояние тела без передачи возможности изменить массу или векторы.
double CelestialBody::mass() const {
    return m1;
}

const VectorND& CelestialBody::position() const {
    return p1;
}

const VectorND& CelestialBody::velocity() const {
    return v1;
}

// Сеттеры обновляют состояние только после успешных проверок.
void CelestialBody::setMass(double m) {
    requireValidMass(m);
    m1 = m;
}

void CelestialBody::setPosition(const VectorND& p) {
    requireFinite(p);
    if (p.dimension() != p1.dimension()) {
        throw std::invalid_argument("Position dimension does not match the body");
    }
    p1 = p;
}

void CelestialBody::setVelocity(const VectorND& v) {
    requireFinite(v);
    if (v.dimension() != v1.dimension()) {
        throw std::invalid_argument("Velocity dimension does not match the body");
    }
    v1 = v;
}

void CelestialBody::setState(const VectorND& p, const VectorND& v) {
    requireFinite(p);
    requireFinite(v);
    if (p.dimension() != v.dimension()) {
        throw std::invalid_argument("State vector dimensions do not match");
    }
    p1 = p;
    v1 = v;
}

// Масса должна быть конечным положительным числом.
void CelestialBody::requireValidMass(double m) const {
    if (!std::isfinite(m) || m <= 0.0) {
        throw std::invalid_argument("Mass must be finite and positive");
    }
}

// Запрет NaN и бесконечности предотвращает некорректный физический расчёт.
void CelestialBody::requireFinite(const VectorND& vector) const {
    for (std::size_t i = 0; i < vector.dimension(); ++i) {
        if (!std::isfinite(vector[i])) {
            throw std::invalid_argument("Vector components must be finite");
        }
    }
}
