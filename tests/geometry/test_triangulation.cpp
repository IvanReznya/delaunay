#include "check.h"
#include "geometry/polygons.h"
#include "geometry/triangulation.h"
#include <algorithm>
#include <cmath>
#include <map>
#include <random>
#include <set>
using namespace geometry;
long double cross(Point a, Point b, Point c) {
    return (static_cast<long double>(b.x) - a.x) * (static_cast<long double>(c.y) - a.y) -
           (static_cast<long double>(b.y) - a.y) * (static_cast<long double>(c.x) - a.x);
}
void verify(std::vector<Point> input) {
    auto m = delaunayTriangulation(input);
    auto hull = convexHull(input);
    if (hull.size() < 3) {
        check(m.triangles.empty(), "degenerate set");
        return;
    }
    std::set<size_t> used;
    std::map<std::pair<size_t, size_t>, int> edges;
    long double area = 0;
    for (auto t : m.triangles) {
        for (auto i : t) {
            check(i < m.points.size(), "valid index");
            used.insert(i);
        }
        auto a = m.points[t[0]], b = m.points[t[1]], c = m.points[t[2]];
        auto det = cross(a, b, c);
        check(det > 0, "positive nonzero triangle");
        area += det / 2;
        for (int k = 0; k < 3; ++k) {
            auto key = std::minmax(t[k], t[(k + 1) % 3]);
            check(++edges[key] <= 2, "manifold edges");
        }
        // Независимая проверка: расстояния до центра описанной окружности.
        auto circle = circumcircle(a, b, c);
        check(circle.valid, "finite circle");
        for (auto p : m.points) {
            long double dx = static_cast<long double>(p.x) - circle.center.x,
                        dy = static_cast<long double>(p.y) - circle.center.y;
            long double r2 = static_cast<long double>(circle.radius) * circle.radius;
            check(dx * dx + dy * dy >= r2 - 1e-7L * std::max(1.L, r2), "empty circumcircle");
        }
    }
    check(used.size() == m.points.size(), "all unique points used");
    check(m.points.size() + m.triangles.size() == edges.size() + 1, "Euler relation");
    check(std::abs(area - polygonArea(hull)) < 1e-7L * std::max(1., polygonArea(hull)),
          "covers hull area");
}
int main() {
    verify({});
    verify({{1, 1}});
    verify({{0, 0}, {1, 1}, {2, 2}});
    verify({{0, 0}, {2, 0}, {0, 2}});
    auto square = delaunayTriangulation({{0, 0}, {2, 0}, {2, 2}, {0, 2}});
    check(square.triangles.size() == 2, "cocircular square");
    verify({{0, 0}, {2, 0}, {2, 2}, {0, 2}});
    verify({{0, 0}, {4, 0}, {4, 4}, {0, 4}, {2, 2}, {2, 0}, {4, 2}, {2, 4}, {0, 2}, {2, 2}});
    verify({{0, 0}, {1000000, 0}, {1, 0.00001}, {3, 0.00002}});
    verify({{1e9, 1e9}, {1e9 + 4, 1e9}, {1e9 + 4, 1e9 + 4}, {1e9, 1e9 + 4}, {1e9 + 2, 1e9 + 2}});
    std::mt19937 generator(42);
    std::uniform_int_distribution<int> value(-500, 500);
    for (int run = 0; run < 100; ++run) {
        std::vector<Point> points;
        for (int i = 0; i < 30; ++i)
            points.push_back({double(value(generator)), double(value(generator))});
        verify(points);
    }
    check(!circumcircle({0, 0}, {1, 1}, {2, 2}).valid, "collinear circle");
}
