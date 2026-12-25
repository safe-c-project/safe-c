// project: Ladybird
// ref: https://github.com/LadybirdBrowser/ladybird/commit/9d33add9bf9d1e48be2d9e0cb4f0da3eec811d96
// cause: the old style is read after installing the new one let go of the last reference to it
#include <cstdio>
#include <memory>
#include <string>

struct Style {
  std::string display = std::string("none, before any transition has started");
};
class Element {
public:
  void install(const Style &style) { style_ = std::make_shared<const Style>(style); }
  const Style &style() const { return *style_; }

private:
  std::shared_ptr<const Style> style_ = std::make_shared<const Style>();
};

bool replace_style(Element &e, const Style &next) {
  const Style &before = e.style();
  e.install(next);
  bool was_none = before.display.starts_with("none");
  return was_none;
}

int main() {
  Element e;
  Style block{std::string("block, with a long tail so it is on the heap")};
  bool first = replace_style(e, block);
  bool second = replace_style(e, block);
  std::printf("%d %d\n", first ? 1 : 0, second ? 1 : 0);
}
