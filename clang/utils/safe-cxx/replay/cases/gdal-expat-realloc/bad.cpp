// project: GDAL
// ref: https://github.com/OSGeo/gdal/commit/148115fcc40f1651a5d15fa34c9a8c528e7147bb
// cause: CVE-2019-17545: a reallocation that is refused frees the old block, and the parser, which still owns it, frees it again
#include <algorithm>
#include <cstdio>
#include <vector>

constexpr std::size_t kLimit = 1 << 16;

// Same contract as realloc: null on failure, and then the caller keeps the old block.
char *expat_realloc(char *old, std::size_t old_size, std::size_t size) {
  if (size > kLimit) {
    delete[] old;
    return nullptr;
  }
  char *block = new char[size];
  for (std::size_t i = 0; i < old_size; i++) block[i] = old[i];
  delete[] old;
  return block;
}

class Parser {
public:
  Parser() : pool(new char[64]), size(64) {}
  ~Parser() { delete[] pool; }
  bool grow() {
    char *bigger = expat_realloc(pool, size, size * 8);
    if (!bigger) return false;
    pool = bigger;
    size *= 8;
    return true;
  }

private:
  char *pool;
  std::size_t size = 0;
};

int main() {
  Parser parser;
  int grown = 0;
  while (parser.grow()) grown++;
  std::printf("%d\n", grown);
}
