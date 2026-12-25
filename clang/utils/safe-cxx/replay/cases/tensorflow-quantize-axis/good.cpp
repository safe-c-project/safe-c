// project: TensorFlow
// ref: https://github.com/tensorflow/tensorflow/commit/eccb7ec454e6617738554a255d77f08e60ee0808
// fix: CVE-2020-15265: compare the axis with the rank
#include <cstdio>
#include <stdexcept>
#include <vector>

struct Tensor {
  std::vector<long> dims;
  std::vector<float> values;
};

struct QuantizeOp {
  int axis = -1;
  std::vector<float> input_min;

  float compute(const Tensor &input) const {
    if (axis < -1 || axis >= static_cast<int>(input.dims.size())) throw std::runtime_error("Shape must be at least rank axis + 1");
    const long depth = axis == -1 ? 1 : input.dims[static_cast<std::size_t>(axis)];
    float lowest = 0;
    for (long i = 0; i < depth && i < static_cast<long>(input_min.size()); i++)
      lowest += input_min[static_cast<std::size_t>(i)];
    return lowest + input.values.at(0);
  }
};

int main() {
  Tensor input;
  input.dims.push_back(2);
  input.values = std::vector<float>{2.5f, 2.5f};
  QuantizeOp op;
  op.input_min = std::vector<float>{0, 0};
  try {
    std::printf("%.1f\n", op.compute(input));
    op.axis = 1;
    std::printf("%.1f\n", op.compute(input));
  } catch (const std::runtime_error &e) {
    std::printf("%s\n", e.what());
  }
}
