// project: Protocol Buffers
// ref: https://github.com/protocolbuffers/protobuf/security/advisories/GHSA-h5g9-ghrj-76p5
// cause: CVE-2024-2410: the JSON lexer keeps a view of a stream chunk that is freed when the next chunk is read, then puts it in an error message
#include <cstdio>
#include <string>
#include <string_view>
#include <vector>

class ChunkStream {
public:
  explicit ChunkStream(std::vector<std::string> chunks) : chunks_(std::move(chunks)) {}
  bool next() {
    if (at_ == chunks_.size()) return false;
    current_ = std::string(chunks_[at_]);
    ++at_;
    return true;
  }
  std::string_view chunk() const { return current_; }

private:
  std::vector<std::string> chunks_;
  std::size_t at_ = 0;
  std::string current_;
};

std::string parse(ChunkStream &in) {
  if (!in.next()) return std::string("empty");
  std::string_view token = in.chunk().substr(1);
  while (in.next())
    if (in.chunk().find('}') == std::string_view::npos) {
      std::string message("invalid token after ");
      for (char c : token) message.push_back(c);
      return message;
    }
  return std::string("ok");
}

int main() {
  std::vector<std::string> chunks;
  chunks.push_back(std::string("{\"a-long-key-split-over-chunks"));
  chunks.push_back(std::string("-that-continues-in-the-next-chunk-of-the-stream-without-an-end"));
  ChunkStream in(chunks);
  std::printf("%s\n", parse(in).c_str());
}
