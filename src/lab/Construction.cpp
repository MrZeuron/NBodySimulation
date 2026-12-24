#include "Construction.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <utility>

namespace {
constexpr double PI_VALUE = 3.14159265358979323846;
double segmentDistance(const VectorND& p, const VectorND& a, const VectorND& b) {
    VectorND df = b - a;
    double q = df.squaredNorm();
    double t = q > 0 ? std::clamp((p - a).dot(df) / q, 0.0, 1.0) : 0.0;
    return (p - a - df * t).norm();
}
}

bool Construction::valid() const {
    std::size_t count = tool == DrawingTool::Pencil ? ps.size() :
        tool == DrawingTool::Ellipse || tool == DrawingTool::Protractor ? 3 : 2;
    if (tool < DrawingTool::Pencil || tool > DrawingTool::Protractor ||
        ps.size() < 2 || ps.size() != count || ps.size() > DrawingBoard::MAX_POINTS) return false;
    for (const auto& p : ps) {
        for (int ax = 0; ax < 2; ++ax) {
            if (!std::isfinite(p[ax]) || std::abs(p[ax]) > 1e9) return false;
        }
    }
    if ((ps[1] - ps[0]).norm() < 1e-8) return false;
    if (tool == DrawingTool::Ellipse && minorRadius() < 1e-8) return false;
    return tool != DrawingTool::Protractor || (ps[2] - ps[0]).norm() > 1e-8;
}

double Construction::minorRadius() const {
    if (ps.size() < 3) return 0;
    VectorND df = ps[1] - ps[0];
    double l = df.norm();
    return l > 0 ? std::abs(df[0] * (ps[2][1] - ps[0][1]) -
                          df[1] * (ps[2][0] - ps[0][0])) / l : 0;
}

double Construction::angle() const {
    if (ps.size() < 3) return 0;
    VectorND a = ps[1] - ps[0], b = ps[2] - ps[0];
    double l = a.norm() * b.norm();
    return l > 0 ? std::acos(std::clamp(a.dot(b) / l, -1.0, 1.0)) * 180.0 / PI_VALUE : 0;
}

std::vector<VectorND> Construction::outline(int segments) const {
    if (ps.size() < 2) return ps;
    if (tool == DrawingTool::Protractor && ps.size() == 3) return {ps[1], ps[0], ps[2]};
    if (tool != DrawingTool::Circle && tool != DrawingTool::Ellipse) return ps;
    VectorND major = ps[1] - ps[0];
    double r = major.norm();
    if (r < 1e-10) return {};
    VectorND minor(2);
    minor[0] = -major[1] / r;
    minor[1] = major[0] / r;
    minor = minor * (tool == DrawingTool::Circle ? r : minorRadius());
    std::vector<VectorND> res;
    segments = std::clamp(segments, 24, 720);
    res.reserve(segments + 1);
    for (int ix = 0; ix <= segments; ++ix) {
        double t = 2 * PI_VALUE * ix / segments;
        res.push_back(ps[0] + major * std::cos(t) + minor * std::sin(t));
    }
    return res;
}

double Construction::distanceTo(const VectorND& p) const {
    auto points = outline(240);
    double best = std::numeric_limits<double>::infinity();
    for (std::size_t ix = 1; ix < points.size(); ++ix) {
        best = std::min(best, segmentDistance(p, points[ix - 1], points[ix]));
    }
    return best;
}

void DrawingBoard::remember(Action action) {
    if (history.size() >= 24) history.erase(history.begin());
    history.push_back(std::move(action));
}

void DrawingBoard::add(const Construction& d) {
    if (!d.valid()) throw std::invalid_argument("Некорректное построение");
    std::size_t count = d.ps.size();
    for (const auto& item : ds) count += item.ps.size();
    if (ds.size() >= MAX_DRAWINGS || count > MAX_POINTS) {
        throw std::invalid_argument("Достигнут предел построений: удалите лишнее");
    }
    remember({Action::Add, ds.size(), {}});
    ds.push_back(d);
}

bool DrawingBoard::eraseAt(const VectorND& p, double tolerance) {
    for (std::size_t ix = ds.size(); ix > 0; --ix) {
        if (ds[ix - 1].distanceTo(p) <= tolerance) {
            remember({Action::Erase, ix - 1, {ds[ix - 1]}});
            ds.erase(ds.begin() + ix - 1);
            return true;
        }
    }
    return false;
}

void DrawingBoard::undo() {
    if (history.empty()) return;
    Action action = std::move(history.back());
    history.pop_back();
    if (action.kind == Action::Add) ds.erase(ds.begin() + action.ix);
    else if (action.kind == Action::Erase) ds.insert(ds.begin() + action.ix, action.ds.front());
    else ds = std::move(action.ds);
}

void DrawingBoard::clear() {
    if (ds.empty()) return;
    remember({Action::Clear, 0, ds});
    ds.clear();
}

void DrawingBoard::restore(const std::vector<Construction>& drawings) {
    DrawingBoard next;
    for (const auto& d : drawings) next.add(d);
    ds = drawings;
    history.clear();
}
