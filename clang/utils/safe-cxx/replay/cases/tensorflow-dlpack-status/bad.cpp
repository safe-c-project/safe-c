// project: TensorFlow
// ref: https://github.com/tensorflow/tensorflow/commit/22e07fb204386768e5bcbea563641ea11f96ceb8
// cause: CVE-2020-15191: a failed lookup sets a status that nobody reads, and the null handle is used
#include <cstdio>
#include <memory>
#include <optional>
#include <string>
#include <vector>

struct Status {
  std::string message;
  bool ok() const { return message.empty(); }
};
struct TensorHandle {
  std::vector<long> dims;
  std::vector<float> data;
};
struct PyValue {
  std::optional<TensorHandle> tensor;
};

std::unique_ptr<const TensorHandle> _Nullable tensor_from_handle(const PyValue &value, Status &status) {
  if (!value.tensor) {
    status.message = std::string("not a tensor");
    return nullptr;
  }
  return std::make_unique<const TensorHandle>(*value.tensor);
}

std::size_t to_dlpack(const PyValue &value) {
  Status status;
  std::unique_ptr<const TensorHandle> tensor = tensor_from_handle(value, status);
  return tensor->dims.size() + tensor->data.size();
}

int main() {
  PyValue tensor;
  tensor.tensor = TensorHandle{std::vector<long>{2}, std::vector<float>{1, 2}};
  std::printf("%zu\n", to_dlpack(tensor));
  PyValue list; // a Python list is passed instead of a tensor
  std::printf("%zu\n", to_dlpack(list));
}
