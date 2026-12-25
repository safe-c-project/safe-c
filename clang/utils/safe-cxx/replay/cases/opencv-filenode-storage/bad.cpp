// project: OpenCV
// ref: https://github.com/opencv/opencv/commit/ffe0d504471435f83eca9bd5ddfa6769ccc26d67
// cause: a node points at the user's storage object, which is closed or moved while the node is in use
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
  FileNode(const Storage &fs, std::size_t at) : fs_(fs), at_(at) {}
  std::string value() const { return fs_.values.at(at_); }

private:
  const Storage &fs_;
  std::size_t at_ = 0;
};

int main() {
  Storage s;
  s.values.push_back(std::string("camera_matrix, stored as a long string value"));
  auto fs = std::make_unique<Storage>(s);
  FileNode node(*fs, 0);
  fs = std::make_unique<Storage>();
  std::printf("%s\n", node.value().c_str());
}
