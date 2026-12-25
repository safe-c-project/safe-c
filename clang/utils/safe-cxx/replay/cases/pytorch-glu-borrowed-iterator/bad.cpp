// project: PyTorch
// ref: https://github.com/pytorch/pytorch/commit/476395523507c9a70a3faa8fd8f24875d85bb1a2
// cause: meta() stores an iterator that borrows two locals, and impl() uses it after meta() returned
#include <cstdio>
#include <optional>
#include <span>
#include <vector>

struct BinaryIterator {
  std::span<const float> a, b;
};

std::vector<float> narrow(const std::vector<float> &self, std::size_t from, std::size_t n) {
  std::vector<float> out;
  for (std::size_t i = 0; i < n; ++i) out.push_back(self[from + i]);
  return out;
}

BinaryIterator meta(const std::vector<float> &self) {
  std::size_t half = self.size() / 2;
  std::vector<float> first = narrow(self, 0, half);
  std::vector<float> second = narrow(self, half, half);
  return BinaryIterator{first, second};
}

float impl(const BinaryIterator &it) {
  float sum = 0;
  for (std::size_t i = 0; i < it.a.size(); ++i) sum += it.a[i] * it.b[i];
  return sum;
}

int main() {
  std::vector<float> self;
  for (int i = 0; i < 64; ++i) self.push_back(static_cast<float>(i));
  BinaryIterator it = meta(self);
  std::printf("%f\n", static_cast<double>(impl(it)));
}
