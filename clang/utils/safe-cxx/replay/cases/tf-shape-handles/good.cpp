// project: TensorFlow
// ref: https://github.com/tensorflow/tensorflow/security/advisories/GHSA-3hxh-8cp2-g4hg
// fix: clone the shapes into the caller's context
#include <cstdio>
#include <span>
#include <vector>

struct InferenceContext {
  std::vector<std::vector<long>> shapes;
};

struct ShapeAndType {
  std::vector<long> shape;
  int dtype = 0;
  ShapeAndType(std::vector<long> s, int t) : shape(std::move(s)), dtype(t) {}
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
