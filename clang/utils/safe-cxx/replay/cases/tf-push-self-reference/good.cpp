// project: TensorFlow
// ref: https://github.com/tensorflow/tensorflow/commit/ce25634e3ec6c79c89645e4c52b004eabb869cb8
// fix: pass a copy
#include <cstdio>
#include <string>
#include <utility>
#include <vector>

class TypeList {
public:
  void push(const std::string &t) {
    if (types_.size() == types_.capacity()) grow();
    types_.push_back(t);
  }
  const std::string &front() const { return types_.front(); }
  std::size_t size() const { return types_.size(); }

private:
  void grow() {
    std::vector<std::string> bigger;
    bigger.reserve(types_.size() * 2 + 1);
    for (const std::string &t : types_) bigger.push_back(t);
    types_ = std::move(bigger);
  }
  std::vector<std::string> types_;
};

int main() {
  TypeList types;
  types.push(std::string("tensor<4x4xf32, a type string on the heap>"));
  types.push(std::string(types.front()));
  std::printf("%zu %s\n", types.size(), types.front().c_str());
}
