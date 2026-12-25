// project: libheif
// ref: https://github.com/strukturag/libheif/commit/f7399b62d7fbc596f1b2871578c1d2053bedf1dd
// cause: CVE-2020-19499: a derived image in a file without an iref box asks the missing box for its references
#include <cstdio>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

struct IrefBox {
  std::map<unsigned, std::vector<unsigned>> references;
  std::vector<unsigned> get_references(unsigned id) const {
    return references.contains(id) ? references.at(id) : std::vector<unsigned>();
  }
};

struct HeifFile {
  std::map<unsigned, std::string> item_types;
  std::shared_ptr<const IrefBox> _Nullable iref_box;
};

std::optional<unsigned> non_virtual_child(const HeifFile &file, unsigned id) {
  const std::string type = file.item_types.at(id);
  if (type != "grid" && type != "iden" && type != "iovl") return id;
  std::vector<unsigned> references = file.iref_box->get_references(id);
  if (references.empty()) return std::nullopt;
  return non_virtual_child(file, references[0]);
}

int main() {
  HeifFile file;
  file.item_types[1] = std::string("hvc1");
  file.item_types[2] = std::string("iden");
  std::printf("%d\n", non_virtual_child(file, 1).has_value());
  std::printf("%d\n", non_virtual_child(file, 2).has_value());
}
