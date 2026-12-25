// project: OpenCV
// ref: https://github.com/opencv/opencv/commit/ffe0d504471435f83eca9bd5ddfa6769ccc26d67
// fix: the node refers to the shared implementation
#include <cstdio>
#include <memory>
#include <string>
#include <utility>
#include <vector>

struct Storage {
  std::vector<std::string> values;
};

class FileNode {
public:
  FileNode(const std::shared_ptr<const Storage> &fs, std::size_t at) : text_(fs ? fs->values.at(at) : std::string()), at_(at) {}
  std::string value() const { return text_ + std::to_string(at_); }

private:
  std::string text_;
  std::size_t at_ = 0;
};

int main() {
  Storage s;
  s.values.push_back(std::string("camera_matrix, stored as a long string value"));
  auto fs = std::make_shared<const Storage>(s);
  FileNode node(fs, 0);
  fs = std::make_shared<const Storage>();
  std::printf("%s\n", node.value().c_str());
}
