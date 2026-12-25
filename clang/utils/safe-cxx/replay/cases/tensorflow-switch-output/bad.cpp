// project: TensorFlow
// ref: https://github.com/tensorflow/tensorflow/commit/da8558533d925694483d2c136a9220d6d49d843c
// cause: CVE-2020-15190: one output of a switch is never set, and the null output is copied into the result list
#include <cstdio>
#include <memory>
#include <vector>

struct Tensor {
  std::vector<float> values;
};

struct OpKernelContext {
  std::vector<std::unique_ptr<const Tensor>> outputs;
  explicit OpKernelContext(std::size_t n) { outputs.resize(n); }
};

void switch_op(OpKernelContext &context, const Tensor &input, bool predicate) {
  const std::size_t port = predicate ? 1 : 0;
  context.outputs.at(port) = std::make_unique<const Tensor>(input);
}

std::vector<Tensor> run_kernel(const Tensor &input, bool predicate) {
  OpKernelContext context(2);
  switch_op(context, input, predicate);
  std::vector<Tensor> outputs;
  for (const std::unique_ptr<const Tensor> &output : context.outputs) {
    outputs.push_back(*output);
  }
  return outputs;
}

int main() {
  Tensor input;
  input.values.resize(4, 1.0f);
  std::printf("%zu\n", run_kernel(input, true).size());
}
