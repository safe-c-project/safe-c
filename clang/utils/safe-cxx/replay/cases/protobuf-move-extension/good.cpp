// project: Protocol Buffers
// ref: https://github.com/protocolbuffers/protobuf/commit/47d8b3f205c4957c02badc66545dc9648bfe9906
// fix: copy the source out and erase it before inserting
#include <cstddef>
#include <cstdio>
#include <string>
#include <utility>
#include <vector>

struct Extension {
  int number = 0;
  std::string payload;
};

class ExtensionSet {
public:
  Extension &insert(int number) {
    flat_.push_back(Extension{number, std::string()});
    return flat_.back();
  }
  std::size_t index_of(int number) const {
    std::size_t i = 0;
    while (i < flat_.size() && flat_[i].number != number) ++i;
    return i;
  }
  void move_extension(int dst, int src) {
    std::size_t at = index_of(src);
    if (at == flat_.size()) return;
    std::string payload = std::move(flat_[at].payload);
    flat_.erase(flat_.begin() + static_cast<std::ptrdiff_t>(at));
    insert(dst).payload = std::move(payload);
  }
  std::size_t payload_size(int number) const { return flat_.at(index_of(number)).payload.size(); }

private:
  std::vector<Extension> flat_;
};

int main() {
  ExtensionSet set;
  set.insert(100).payload = std::string("a serialized extension payload that is on the heap");
  set.move_extension(200, 100);
  std::printf("%zu\n", set.payload_size(200));
}
