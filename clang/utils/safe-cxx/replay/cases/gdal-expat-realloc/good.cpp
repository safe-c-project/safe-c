// project: GDAL
// ref: https://github.com/OSGeo/gdal/commit/148115fcc40f1651a5d15fa34c9a8c528e7147bb
// fix: CVE-2019-17545: leave the old block alone, modelled as a buffer that is resized in place
#include <algorithm>
#include <cstdio>
#include <vector>

constexpr std::size_t kLimit = 1 << 16;

// False on failure, and then the old content stays.
bool expat_realloc(std::vector<char> &block, std::size_t size) {
  if (size > kLimit) return false;
  block.resize(size);
  return true;
}

class Parser {
public:
  Parser() : pool(64) {}
  bool grow() { return expat_realloc(pool, pool.size() * 8); }

private:
  std::vector<char> pool;
};

int main() {
  Parser parser;
  int grown = 0;
  while (parser.grow()) grown++;
  std::printf("%d\n", grown);
}
