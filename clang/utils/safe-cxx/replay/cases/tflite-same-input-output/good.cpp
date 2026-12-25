// project: TensorFlow
// ref: https://github.com/tensorflow/tensorflow/commit/d58c96946b2880991d63d1dacacb32f0a4dfa453
// fix: CVE-2020-15210: refuse a node whose inputs and outputs overlap
#include <cstdio>
#include <span>
#include <vector>

using Tensor = std::vector<float>;

struct Node {
  std::size_t input = 0;
  std::size_t output = 0;
};

// Repeats every element.
void tile(std::span<const float> input, Tensor &output, std::size_t times) {
  output = Tensor(input.size() * times);
  for (std::size_t i = 0; i < output.size(); i++) output[i] = input[i / times];
}

bool invoke(std::vector<Tensor> &tensors, const Node &node) {
  if (node.input >= tensors.size() || node.output >= tensors.size()) return false;
  if (node.input == node.output) return false;
  const Tensor input = tensors[node.input];
  tile(input, tensors[node.output], 8);
  return true;
}

void prepare(Tensor &tensor) {
  tensor.resize(16, 1.5f);
  tensor.shrink_to_fit();
}

int main() {
  std::vector<Tensor> tensors(2);
  prepare(tensors[0]);
  std::printf("%d\n", invoke(tensors, Node{0, 1}));
  std::printf("%d\n", invoke(tensors, Node{0, 0}));
  std::printf("%zu\n", tensors[1].size());
}
