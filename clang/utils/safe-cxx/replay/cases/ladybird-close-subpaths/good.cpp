// project: Ladybird
// ref: https://github.com/LadybirdBrowser/ladybird/commit/26e56bdd0856fb09900ec9255569e44e70653430
// fix: loop over an index up to the original size
#include <cstdio>
#include <vector>

enum class Kind { Move, Line };
struct Segment {
  Kind kind = Kind::Move;
  int x = 0;
};
class Path {
public:
  void add(Kind kind, int x) { segments_.push_back(Segment{kind, x}); }
  void close_all_subpaths() {
    int start = 0;
    bool open = false;
    const std::size_t count = segments_.size();
    for (std::size_t i = 0; i < count; ++i) {
      const Segment s = segments_[i];
      if (s.kind == Kind::Move) {
        if (open) add(Kind::Line, start);
        start = s.x;
        open = false;
      } else {
        open = true;
      }
    }
    if (open) add(Kind::Line, start);
  }
  std::size_t size() const { return segments_.size(); }

private:
  std::vector<Segment> segments_;
};

int main() {
  Path p;
  p.add(Kind::Move, 0);
  p.add(Kind::Line, 5);
  p.add(Kind::Move, 10);
  p.add(Kind::Line, 15);
  p.close_all_subpaths();
  std::printf("%zu\n", p.size());
}
