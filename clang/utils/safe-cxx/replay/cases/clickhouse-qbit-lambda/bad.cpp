// project: ClickHouse
// ref: https://github.com/ClickHouse/ClickHouse/commit/401b55071c697733fd0363215599e08a4a89da5d
// cause: a returned lambda captures a local const reference and parameters by reference
#include <cstdio>
#include <memory>
#include <string>

struct ArrayType {
  std::string nested;
  int dimension = 0;
};

auto make_wrapper(const ArrayType &from) {
  std::string nested = "Nullable(" + from.nested + ")";
  return [&](int rows) { return static_cast<int>(nested.size()) * rows; };
}

int main() {
  ArrayType t{std::string("LowCardinality(FixedString(32))"), 8};
  auto wrapper = make_wrapper(t);
  std::printf("%d\n", wrapper(4));
}
