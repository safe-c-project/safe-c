// project: TensorFlow
// ref: https://github.com/tensorflow/tensorflow/commit/22e07fb204386768e5bcbea563641ea11f96ceb8
// cause: CVE-2020-15193: any Python object is cast to the tensor type, and the fields read lie past its memory
#include <cstdio>
#include <memory>
#include <vector>

enum class PyType { List, EagerTensor };

struct PyObject {
  explicit PyObject(PyType t) : type(t) {}
  virtual ~PyObject() = default;
  PyType type = PyType::List;
};
struct PyList : PyObject {
  PyList() : PyObject(PyType::List) {}
};
struct EagerTensor : PyObject {
  EagerTensor() : PyObject(PyType::EagerTensor) {}
  long handle = 42;
  std::vector<float> data;
};

long eager_tensor_handle(const PyObject &object) {
  return static_cast<const EagerTensor &>(object).handle;
}

int main() {
  std::vector<std::unique_ptr<const PyObject>> arguments;
  arguments.push_back(std::make_unique<const EagerTensor>());
  arguments.push_back(std::make_unique<const PyList>());
  for (const std::unique_ptr<const PyObject> &a : arguments) std::printf("%d\n", eager_tensor_handle(*a) == 42);
}
