#include "geometry/triangulation.h"
#include "geometry/polygons.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <map>
#include <stdexcept>
namespace geometry {
namespace {
long double turn(Point a, Point b, Point c) {
    return (static_cast<long double>(b.x) - a.x) * (static_cast<long double>(c.y) - a.y) -
           (static_cast<long double>(b.y) - a.y) * (static_cast<long double>(c.x) - a.x);
}
bool insideCircle(Point a, Point b, Point c, Point p) {
    long double ax = static_cast<long double>(a.x) - p.x, ay = static_cast<long double>(a.y) - p.y;
    long double bx = static_cast<long double>(b.x) - p.x, by = static_cast<long double>(b.y) - p.y;
    long double cx = static_cast<long double>(c.x) - p.x, cy = static_cast<long double>(c.y) - p.y;
    auto u = (ax * ax + ay * ay) * (bx * cy - by * cx),
         v = (bx * bx + by * by) * (ax * cy - ay * cx),
         w = (cx * cx + cy * cy) * (ax * by - ay * bx);
    // Для почти одной окружности оставляем существующую диагональ, чтобы избежать циклов.
    return u - v + w > 64 * std::numeric_limits<long double>::epsilon() *
                           (std::abs(u) + std::abs(v) + std::abs(w));
}
} // namespace
Triangulation delaunayTriangulation(std::vector<Point> points) {
    auto hull = convexHull(points); // Проверка конечности и обработка вырожденности.
    std::sort(points.begin(), points.end(),
              [](Point a, Point b) { return a.x < b.x || (a.x == b.x && a.y < b.y); });
    points.erase(std::unique(points.begin(), points.end(),
                             [](Point a, Point b) { return a.x == b.x && a.y == b.y; }),
                 points.end());
    Triangulation out{points, {}};
    if (hull.size() < 3)
        return out;
    std::vector<bool> inserted(points.size(), false);
    std::vector<size_t> boundary;
    for (auto p : hull)
        for (size_t i = 0; i < points.size(); ++i)
            if (points[i].x == p.x && points[i].y == p.y) {
                boundary.push_back(i);
                inserted[i] = true;
                break;
            }
    auto append = [&](std::vector<Triangle> &dest, size_t a, size_t b, size_t c) {
        auto t = turn(points[a], points[b], points[c]);
        if (t == 0)
            return;
        if (t < 0)
            std::swap(b, c);
        dest.push_back({a, b, c});
    };
    for (size_t i = 1; i + 1 < boundary.size(); ++i)
        append(out.triangles, boundary[0], boundary[i], boundary[i + 1]);
    for (size_t i = 0; i < points.size(); ++i)
        if (!inserted[i]) {
            std::vector<Triangle> next;
            bool found = false;
            for (auto t : out.triangles) {
                if (turn(points[t[0]], points[t[1]], points[i]) >= 0 &&
                    turn(points[t[1]], points[t[2]], points[i]) >= 0 &&
                    turn(points[t[2]], points[t[0]], points[i]) >= 0) {
                    found = true;
                    // При попадании на ребро делятся оба соседних треугольника; нулевые
                    // отбрасываются.
                    for (int k = 0; k < 3; ++k)
                        append(next, t[k], t[(k + 1) % 3], i);
                } else
                    next.push_back(t);
            }
            if (!found)
                throw std::runtime_error("Не удалось вставить точку в триангуляцию");
            out.triangles = std::move(next);
        }
    // Перевороты Лоусона: у каждого внутреннего ребра проверяем противоположную точку.
    for (;;) {
        struct Neighbor {
            size_t triangle, opposite;
        };
        std::map<std::pair<size_t, size_t>, Neighbor> edges;
        bool flipped = false;
        for (size_t i = 0; i < out.triangles.size() && !flipped; ++i) {
            auto t = out.triangles[i];
            for (int k = 0; k < 3; ++k) {
                size_t a = t[k], b = t[(k + 1) % 3], c = t[(k + 2) % 3];
                auto key = std::minmax(a, b);
                auto it = edges.find(key);
                if (it == edges.end()) {
                    edges.emplace(key, Neighbor{i, c});
                    continue;
                }
                size_t d = it->second.opposite;
                // Новая диагональ допустима только в выпуклом четырехугольнике.
                auto s1 = turn(points[c], points[d], points[a]),
                     s2 = turn(points[c], points[d], points[b]);
                if (((s1 > 0 && s2 < 0) || (s1 < 0 && s2 > 0)) &&
                    insideCircle(points[a], points[b], points[c], points[d])) {
                    std::vector<Triangle> replacement;
                    append(replacement, c, d, a);
                    append(replacement, d, c, b);
                    out.triangles[i] = replacement[0];
                    out.triangles[it->second.triangle] = replacement[1];
                    flipped = true;
                    break;
                }
            }
        }
        if (!flipped)
            break;
    }
    return out;
}
Circle circumcircle(Point a, Point b, Point c) {
    long double bx = static_cast<long double>(b.x) - a.x, by = static_cast<long double>(b.y) - a.y;
    long double cx = static_cast<long double>(c.x) - a.x, cy = static_cast<long double>(c.y) - a.y;
    long double d = 2 * (bx * cy - by * cx);
    if (d == 0)
        return {};
    auto bl = bx * bx + by * by, cl = cx * cx + cy * cy;
    long double x = (bl * cy - cl * by) / d, y = (bx * cl - cx * bl) / d;
    Circle result{{double(a.x + x), double(a.y + y)}, double(std::hypot(x, y)), true};
    result.valid = std::isfinite(result.center.x) && std::isfinite(result.center.y) &&
                   std::isfinite(result.radius);
    return result;
}
} // namespace geometry
