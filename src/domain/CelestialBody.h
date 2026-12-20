#pragma once
#include "VectorND.h"
#include "Appearance.h"
#include <memory>
#include <string>

// Описывает одно небесное тело и его текущее состояние.
class CelestialBody {
public:
    // Конструктор задаёт массу, положение и начальную скорость.
    CelestialBody(double m, const VectorND& p, const VectorND& v);
    virtual ~CelestialBody() = default;
    virtual std::unique_ptr<CelestialBody> clone() const;
    virtual Appearance appearance() const;
    virtual const char* typeName() const;
    const std::string& name() const;
    void setName(const std::string& n);

    // Безопасно читают данные тела.
    double mass() const;
    const VectorND& position() const;
    const VectorND& velocity() const;

    // Изменяют параметры с проверкой допустимости данных.
    void setMass(double m);
    void setPosition(const VectorND& p);
    void setVelocity(const VectorND& v);
    // Атомарно задаёт пару векторов положения и скорости.
    void setState(const VectorND& p, const VectorND& v);

private:
    std::string n1;
    // Данные, которые принадлежат одному конкретному телу.
    double m1;
    VectorND p1;
    VectorND v1;

    // Внутренние правила поддерживают корректное состояние объекта.
    void requireValidMass(double m) const;
    void requireFinite(const VectorND& vector) const;
};
