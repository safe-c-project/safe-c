// project: Graphite2
// ref: https://github.com/silnrsi/graphite/commit/db132b4731a9b4c9534144ba3a18e65b390e9ff6
// fix: CVE-2018-7999: remove the mode, so such a face does not load
#include <cstdio>
#include <memory>
#include <string>
#include <vector>

struct Silf {
  unsigned pseudo_glyph = 3;
  unsigned find_pseudo(unsigned codepoint) const { return codepoint > 0xffff ? pseudo_glyph : 0; }
};

struct Face {
  std::unique_ptr<const Silf> _Nullable silf;
};

std::unique_ptr<Face> _Nullable make_face(bool has_tables, bool dumb_rendering) {
  if (!has_tables) return nullptr;
  auto face = std::make_unique<Face>();
  face->silf = std::make_unique<const Silf>();
  return face;
}

std::vector<unsigned> read_text(const Face &face, const std::vector<unsigned> &text) {
  std::vector<unsigned> glyphs;
  if (!face.silf) return glyphs;
  for (unsigned c : text) {
    unsigned glyph = c < 256 ? c : 0;
    if (glyph == 0) glyph = face.silf->find_pseudo(c);
    glyphs.push_back(glyph);
  }
  return glyphs;
}

int main() {
  std::unique_ptr<Face> face = make_face(false, true);
  if (face) std::printf("%zu\n", read_text(*face, std::vector<unsigned>{'a', 0x1f600}).size());
}
