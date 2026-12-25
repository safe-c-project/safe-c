// project: TensorFlow
// ref: https://github.com/tensorflow/tensorflow/security/advisories/GHSA-3hxh-8cp2-g4hg
// cause: CVE-2021-37690: output shapes point into an inference context that is destroyed when the function returns
#include <cstdio>
#include <span>
#include <vector>

struct InferenceContext {
  std::vector<std::vector<long>> shapes;
};

struct ShapeAndType {
  std::span<const long> shape;
  int dtype = 0;
  ShapeAndType(std::span<const long> s, int t) : shape(s), dtype(t) {}
};

ShapeAndType run_shape_function(int rank) {
  InferenceContext context;
  context.shapes.push_back(std::vector<long>(static_cast<std::size_t>(rank), 16));
  return ShapeAndType(context.shapes[0], 1);
}

int main() {
  ShapeAndType out = run_shape_function(12);
  long elements = 0;
  for (long d : out.shape) elements += d;
  std::printf("%ld\n", elements);
}
