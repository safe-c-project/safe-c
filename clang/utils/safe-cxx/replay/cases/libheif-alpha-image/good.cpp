// project: libheif
// ref: https://github.com/strukturag/libheif/commit/995a4283d8ed2d0d2c1ceb1a577b993df2f0e014
// fix: CVE-2019-11471: return an error when the lookup fails
#include <cstdio>
#include <map>
#include <memory>
#include <string>
#include <vector>

struct Image {
  unsigned id = 0;
  unsigned alpha_of = 0;
  bool is_alpha = false;
  std::vector<unsigned> alpha_channels;
};

struct HeifContext {
  std::map<unsigned, Image> all_images;

  std::string link_alpha_images(const std::vector<unsigned> &ids) {
    for (unsigned id : ids) {
      const Image image = all_images.at(id);
      if (!image.is_alpha) continue;
      auto master = all_images.find(image.alpha_of);
      if (master == all_images.end()) return std::string("Non-existing alpha image referenced");
      master->second.alpha_channels.push_back(image.id);
    }
    return std::string("ok");
  }
};

int main() {
  auto context = std::make_unique<HeifContext>();
  Image master;
  master.id = 1;
  Image alpha;
  alpha.id = 2;
  alpha.is_alpha = true;
  alpha.alpha_of = 77;
  context->all_images[1] = master;
  context->all_images[2] = alpha;
  std::printf("%s\n", context->link_alpha_images(std::vector<unsigned>{1, 2}).c_str());
}
