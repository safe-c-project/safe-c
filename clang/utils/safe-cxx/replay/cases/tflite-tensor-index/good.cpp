// project: TensorFlow
// ref: https://github.com/tensorflow/tensorflow/commit/00302787b788c5ff04cb6f62aed5a74d936e86c0
// fix: CVE-2020-15211: get the tensor with a function that can fail
#include <cstdio>
#include <optional>
#include <vector>

constexpr int kOptionalTensor = -1;

struct Tensor {
  std::vector<int> dims;
};
struct Node {
  std::vector<int> inputs;
};

struct Context {
  std::vector<Tensor> tensors;

  std::optional<Tensor> get_input(const Node &node, std::size_t index) const {
    const int at = node.inputs.at(index);
    if (at == kOptionalTensor || at < 0 || static_cast<std::size_t>(at) >= tensors.size()) return std::nullopt;
    return tensors[static_cast<std::size_t>(at)];
  }
};

int prepare(const Context &context, const Node &node) {
  const std::optional<Tensor> lookup = context.get_input(node, 0);
  return lookup ? static_cast<int>(lookup->dims.size()) : -1;
}

int main() {
  Context context;
  context.tensors.resize(2);
  context.tensors[1].dims = std::vector<int>{4, 4};
  Node node;
  node.inputs.push_back(1);
  std::printf("%d\n", prepare(context, node));
  Node crafted;
  crafted.inputs.push_back(kOptionalTensor);
  std::printf("%d\n", prepare(context, crafted));
}
