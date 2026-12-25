// project: libstaroffice
// ref: https://github.com/fosnola/libstaroffice/commit/2d6253c7a692a3d92785dd990fce7256ea05e794
// cause: CVE-2017-9432: the inner loop stores with the outer loop's index
#include <array>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

struct Selection {
  std::string name;
  int first = 0;
  int last = 0;
};

class Input {
public:
  explicit Input(std::vector<std::uint8_t> b) : bytes(std::move(b)) {}
  int read_int() {
    int v = pos < bytes.size() ? bytes[pos] : 0;
    pos++;
    return v;
  }

private:
  std::vector<std::uint8_t> bytes;
  std::size_t pos = 0;
};

std::vector<Selection> read_database_name(Input &input) {
  std::vector<Selection> list;
  const int count = input.read_int();
  for (int i = 0; i < count; i++) {
    std::array<int, 2> positions = {0, 0};
    for (int j = 0; j < 2; j++) positions[static_cast<std::size_t>(i)] = input.read_int();
    list.push_back(Selection{std::string("table"), positions[0], positions[1]});
  }
  return list;
}

int main() {
  Input input(std::vector<std::uint8_t>{4, 1, 2, 3, 4, 5, 6, 7, 8});
  std::printf("%zu\n", read_database_name(input).size());
}
