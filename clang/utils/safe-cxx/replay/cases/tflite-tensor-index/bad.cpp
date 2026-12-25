// project: TensorFlow
// ref: https://github.com/tensorflow/tensorflow/commit/00302787b788c5ff04cb6f62aed5a74d936e86c0
// cause: CVE-2020-15211: -1 means an optional tensor in the file, and operators that do not expect it index the tensors with it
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

  const Tensor &get_input(const Node &node, std::size_t index) const {
    return tensors[static_cast<std::size_t>(node.inputs.at(index))];
  }
};

int prepare(const Context &context, const Node &node) {
  const Tensor &lookup = context.get_input(node, 0);
  return static_cast<int>(lookup.dims.size());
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
