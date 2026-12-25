// project: TensorFlow
// ref: https://github.com/tensorflow/tensorflow/commit/0b5662bc2be13a8c8f044d925d87fb6e56247cd8
// cause: CVE-2020-15209: a model can make a node read a tensor that has a size and no buffer
#include <cstdio>
#include <memory>
#include <optional>
#include <vector>

using Buffer = std::vector<float>;

struct Tensor {
  std::size_t elements = 0;
  std::unique_ptr<const Buffer> _Nullable data;
};

struct Subgraph {
  std::vector<Tensor> tensors;

  std::optional<float> invoke_sum(std::size_t input) const {
    const Tensor &tensor = tensors.at(input);
    if (tensor.elements == 0) return 0.0f;
    float sum = 0;
    for (std::size_t i = 0; i < tensor.elements; i++) sum += tensor.data->at(i);
    return sum;
  }
};

int main() {
  Subgraph graph;
  graph.tensors.resize(2);
  graph.tensors[0].elements = 3;
  graph.tensors[0].data = std::make_unique<const Buffer>(std::vector<float>{1, 2, 3});
  graph.tensors[1].elements = 3; // marked as a read-write tensor in the file, so nothing was loaded
  std::printf("%d\n", graph.invoke_sum(0).has_value());
  std::printf("%d\n", graph.invoke_sum(1).has_value());
}
