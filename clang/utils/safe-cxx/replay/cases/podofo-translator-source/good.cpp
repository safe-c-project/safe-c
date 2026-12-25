// project: PoDoFo
// ref: https://github.com/jjanku/podofo/commit/ada821df68fb0bf673840ed525daf4ec709dbfd9
// fix: CVE-2019-9199: raise an error when the page is missing
#include <cstdio>
#include <memory>
#include <stdexcept>
#include <vector>

struct Rect {
  double left = 0;
  double width = 595;
};
struct Page {
  Rect media_box;
};

class Document {
public:
  int page_count = 0; // from the page tree, not from the pages that exist
  void add(const Page &page) { pages.push_back(std::make_unique<const Page>(page)); }
  std::unique_ptr<const Page> _Nullable get_page(std::size_t n) const {
    if (n >= pages.size()) return nullptr;
    return std::make_unique<const Page>(*pages[n]);
  }

private:
  std::vector<std::unique_ptr<const Page>> pages;
};

double source_width(const Document &document) {
  if (document.page_count <= 0) return 0;
  std::unique_ptr<const Page> first = document.get_page(0);
  if (!first) throw std::runtime_error("First page (0) of source document not found");
  return first->media_box.width - first->media_box.left;
}

int main() {
  Document document;
  document.page_count = 1;
  try {
    std::printf("%.1f\n", source_width(document));
  } catch (const std::runtime_error &e) {
    std::printf("%s\n", e.what());
  }
}
