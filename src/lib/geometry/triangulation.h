#pragma once
#include "geometry/point.h"
#include <array>
#include <cstddef>
#include <vector>
namespace geometry {
using Triangle = std::array<std::size_t, 3>;
struct Triangulation {
    std::vector<Point> points;
    std::vector<Triangle> triangles;
};
struct Circle {
    Point center;
    double radius = 0;
    bool valid = false;
};
// Индексы треугольников ссылаются на points результата (дубли удалены).
Triangulation delaunayTriangulation(std::vector<Point> points);
Circle circumcircle(Point a, Point b, Point c);
} // namespace geometry
