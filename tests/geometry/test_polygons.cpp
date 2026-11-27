#include "check.h"
#include "geometry/polygons.h"
using namespace geometry;
int main() {
    check(convexHull({}).empty(), "empty hull");
    check(convexHull({{1, 2}, {1, 2}}).size() == 1, "duplicate point");
    auto line = convexHull({{0, 0}, {1, 1}, {2, 2}, {1, 1}});
    check(line.size() == 2 && line.front().x == 0 && line.back().x == 2, "collinear extremes");
    auto h = convexHull({{0, 0}, {2, 0}, {2, 2}, {0, 2}, {1, 1}, {0, 1}, {2, 0}});
    check(h.size() == 4, "interior and duplicate removed");
    check(polygonArea(h) == 4 && polygonPerimeter(h) == 8, "square metrics");
    check(polygonArea({{0, 0}, {2, 0}, {1, 1}, {2, 2}, {0, 2}}) == 3, "concave area");
    check(polygonArea({{1e12, 1e12}, {1e12 + 2, 1e12}, {1e12 + 2, 1e12 + 2}, {1e12, 1e12 + 2}}) ==
              4,
          "translated area");
}
