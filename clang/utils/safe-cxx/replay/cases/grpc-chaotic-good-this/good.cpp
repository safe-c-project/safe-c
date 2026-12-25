// project: gRPC
// ref: https://github.com/grpc/grpc/commit/b10d7b3d4dae8c868dc3006908f2f611b75c8299
// fix: capture a copy of the sender
#include <cstdio>
#include <functional>
#include <memory>
#include <string>
#include <vector>

struct Sender {
  std::string name;
  std::size_t send(int frame) const { return name.size() + static_cast<std::size_t>(frame); }
};
class StreamDispatch {
public:
  explicit StreamDispatch(std::string name) : outgoing_{std::move(name)} {}
  std::function<std::size_t(int)> on_trailing_metadata() const {
    return [outgoing = outgoing_](int frame) { return outgoing.send(frame); };
  }

private:
  Sender outgoing_;
};

int main() {
  std::vector<std::function<std::size_t(int)>> promises;
  {
    auto stream = std::make_unique<StreamDispatch>(std::string("chaotic-good-outgoing-frames-queue"));
    promises.push_back(stream->on_trailing_metadata());
  }
  std::printf("%zu\n", promises[0](4));
}
