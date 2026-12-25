// project: SerenityOS
// ref: https://github.com/SerenityOS/serenity/commit/bc7d067821b8766ca5510211cdcc4f0511564d38
// fix: pass the stream to the functions that need it
#include <cstdio>
#include <vector>

struct Stream {
  std::vector<int> bytes;
  int read(std::size_t at) const { return bytes.at(at); }
};

Stream open_section(int size) { return Stream{std::vector<int>(static_cast<std::size_t>(size), 2)}; }

class LineProgram {
public:
  explicit LineProgram(const Stream &stream) : version_(stream.read(1)) {}
  int version() const { return version_; }

private:
  int version_ = 0;
};

int main() {
  LineProgram program(open_section(64));
  std::printf("%d\n", program.version());
}
