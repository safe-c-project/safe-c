// project: libtorrent
// ref: https://github.com/arvidn/libtorrent/commit/c3de73f9657266ea85894d16c95d5284d6c4bca9
// fix: hand the parser the buffer again after it moved
#include <cstdio>
#include <span>
#include <string>
#include <vector>

class HttpParser {
public:
  explicit HttpParser(std::span<const char> buffer) : buffer_(buffer) {}
  std::size_t body_lines(std::size_t header) const {
    std::size_t n = 0;
    for (char c : buffer_.subspan(header))
      if (c == '\n') ++n;
    return n;
  }

private:
  std::span<const char> buffer_;
};

void receive(std::vector<char> &buffer, const std::string &data) {
  for (char c : data) buffer.push_back(c);
}

int main() {
  std::vector<char> buffer;
  receive(buffer, std::string("HTTP/1.1 200 OK\r\n\r\nfirst line\n"));
  HttpParser parser{std::span<const char>(buffer)};
  std::printf("%zu\n", parser.body_lines(19));
  receive(buffer, std::string("second line of the body\nthird line of the body\n"));
  HttpParser again{std::span<const char>(buffer)};
  std::printf("%zu\n", again.body_lines(19));
}
