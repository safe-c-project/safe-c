// project: PyTorch
// ref: https://github.com/pytorch/pytorch/commit/704b8d34b25fcb73489cc9834276b0e569244578
// cause: a kernel's tuple of references is stored as is, and the referents die with the call
#include <cstdio>
#include <string>
#include <tuple>
#include <vector>

using Tensor = std::vector<double>;

std::tuple<const Tensor &, const Tensor &> kthvalue_out(const Tensor &values, const Tensor &indices) {
  return std::tuple<const Tensor &, const Tensor &>(values, indices);
}

std::tuple<const Tensor &, const Tensor &> call_boxed(int n) {
  Tensor values(static_cast<std::size_t>(n), 1.5), indices(static_cast<std::size_t>(n), 2.0);
  return kthvalue_out(values, indices);
}

int main() {
  auto out = call_boxed(16);
  double sum = 0;
  for (double d : std::get<0>(out)) sum += d;
  for (double d : std::get<1>(out)) sum += d;
  std::printf("%f\n", sum);
}
