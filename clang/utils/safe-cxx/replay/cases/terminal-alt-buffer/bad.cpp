// project: Windows Terminal
// ref: https://github.com/microsoft/terminal/commit/2bd46701005609a500a6e68b6089b4c8264a3006
// cause: cursor attributes are copied from the alternate buffer after it was freed
#include <cstdio>
#include <memory>
#include <string>
#include <vector>

struct Cursor {
  int size = 25;
  bool visible = true;
};
struct ScreenBuffer {
  std::vector<std::string> rows;
  Cursor cursor;
};
struct Console {
  ScreenBuffer main;
  std::vector<std::unique_ptr<ScreenBuffer>> alternates;
  void remove_alternate() { alternates.pop_back(); }
};

void use_main_buffer(Console &c) {
  const ScreenBuffer &alt = *c.alternates.back();
  c.remove_alternate();
  c.main.cursor.size = alt.cursor.size;
  c.main.cursor.visible = alt.cursor.visible;
}

int main() {
  Console c;
  c.alternates.push_back(std::make_unique<ScreenBuffer>());
  c.alternates.back()->cursor.size = 100;
  use_main_buffer(c);
  std::printf("%d %d\n", c.main.cursor.size, c.main.cursor.visible ? 1 : 0);
}
