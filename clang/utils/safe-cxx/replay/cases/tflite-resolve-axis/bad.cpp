// project: TensorFlow
// ref: https://github.com/tensorflow/tensorflow/commit/2d88f470dea2671b430884260f3626b1fe99830a
// cause: CVE-2020-15207: an axis outside the rank is only checked in debug builds and marks a dimension outside the shape
#include <cstdio>
#include <optional>
#include <vector>

struct Shape {
  std::vector<int> dims;
};

std::optional<std::vector<int>> resolve_axis(int num_dims, const std::vector<int> &axis) {
  std::vector<int> out;
  for (int a : axis) {
    // For three dimensions, [0, 1, 2] is the same as [-3, -2, -1].
    const int current = a < 0 ? a + num_dims : a;
    bool duplicate = false;
    for (int o : out) duplicate = duplicate || o == current;
    if (!duplicate) out.push_back(current);
  }
  return out;
}

std::vector<int> reduced_shape(const Shape &input, const std::vector<int> &axis) {
  std::vector<int> dims = input.dims;
  std::optional<std::vector<int>> resolved = resolve_axis(static_cast<int>(dims.size()), axis);
  if (!resolved) return dims;
  for (int a : *resolved) dims[static_cast<std::size_t>(a)] = 1;
  return dims;
}

int main() {
  Shape input;
  input.dims = std::vector<int>{2, 3, 4};
  std::printf("%d\n", reduced_shape(input, std::vector<int>{-1, 0})[2]);
  std::printf("%d\n", reduced_shape(input, std::vector<int>{-5, 1})[1]);
}
