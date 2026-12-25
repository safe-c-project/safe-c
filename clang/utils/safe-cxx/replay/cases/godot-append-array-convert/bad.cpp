// project: Godot
// ref: https://github.com/godotengine/godot/commit/cbb0e0496961fba0b6d9058b2167832abd6b0ebe
// cause: converting an element calls user code that clears the array being read
#include <cstdio>
#include <functional>
#include <string>
#include <vector>

struct Scene;
struct Variant {
  std::string text;
  std::function<void(Scene &)> on_convert;
};
struct Scene {
  std::vector<Variant> source;
  std::vector<std::string> typed;

  void append_converted() {
    for (std::size_t i = 0; i < source.size(); ++i) {
      const Variant &v = source[i];
      if (v.on_convert) v.on_convert(*this);
      typed.push_back(v.text);
    }
  }
};

int main() {
  Scene s;
  s.source.push_back(Variant{std::string("a resource identifier held on the heap"),
                             [](Scene &scene) { scene.source = std::vector<Variant>(); }});
  s.append_converted();
  std::printf("%zu %s\n", s.typed.size(), s.typed.front().c_str());
}
