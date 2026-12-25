// project: LibreOffice
// ref: https://github.com/LibreOffice/core/commit/62a97e6a561ce65e88d4c537a1b82c336f012722
// fix: CVE-2017-7870: report the failure and do not write
#include <cstdint>
#include <cstdio>
#include <vector>

constexpr std::size_t kMaxPoints = 0xffff;

struct Point {
  std::int32_t x = 0;
  std::int32_t y = 0;
};

class Polygon {
public:
  explicit Polygon(std::size_t n) : points(n) {}
  std::size_t size() const { return points.size(); }

  void insert(std::size_t pos, Point p) {
    if (pos >= points.size()) pos = points.size();
    if (split(pos, 1)) points[pos] = p;
  }

private:
  bool split(std::size_t pos, std::size_t space) {
    if (points.size() + space > kMaxPoints) return false;
    points.resize(points.size() + space);
    for (std::size_t i = points.size() - 1; i >= pos + space; i--) {
      const Point moved = points[i - space];
      points[i] = moved;
    }
    return true;
  }
  std::vector<Point> points;
};

int main() {
  Polygon polygon(kMaxPoints);
  polygon.insert(kMaxPoints, Point{3, 4});
  std::printf("%zu\n", polygon.size());
}
