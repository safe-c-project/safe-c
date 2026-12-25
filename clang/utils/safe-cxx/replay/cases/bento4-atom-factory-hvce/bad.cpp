// project: Bento4
// ref: https://github.com/axiomatic-systems/Bento4/commit/be7185faf7f52674028977dcf501c6039ff03aa5
// cause: CVE-2017-14638: the factory sets the type of an atom whose parser returned null
#include <cstdint>
#include <cstdio>
#include <memory>
#include <vector>

struct Atom {
  std::uint32_t type = 0;
  std::vector<std::uint8_t> payload;
  void set_type(std::uint32_t t) { type = t; }
};

constexpr std::uint32_t kHvcC = 0x68766343;
constexpr std::uint32_t kHvcE = 0x68766345;

std::unique_ptr<Atom> _Nullable create_hvcc(const std::vector<std::uint8_t> &payload) {
  if (payload.size() < 23) return nullptr;
  auto atom = std::make_unique<Atom>();
  atom->type = kHvcC;
  atom->payload = payload;
  return atom;
}

std::unique_ptr<Atom> _Nullable create_atom(std::uint32_t type, const std::vector<std::uint8_t> &payload) {
  std::unique_ptr<Atom> atom;
  switch (type) {
  case kHvcC: atom = create_hvcc(payload); break;
  case kHvcE:
    atom = create_hvcc(payload);
    atom->set_type(kHvcE);
    break;
  default: break;
  }
  return atom;
}

int main() {
  std::vector<std::uint8_t> payload(5);
  std::unique_ptr<Atom> atom = create_atom(kHvcE, payload);
  std::printf("%s\n", atom ? "atom" : "no atom");
}
