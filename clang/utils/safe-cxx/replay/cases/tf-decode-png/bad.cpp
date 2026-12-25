// project: TensorFlow
// ref: https://github.com/tensorflow/tensorflow/security/advisories/GHSA-24x4-6qmh-88qg
// cause: CVE-2022-23584: the error path frees the decoder and then formats its width and height
#include <cstdio>
#include <memory>
#include <string>

struct DecodeContext {
  int width = 0;
  int height = 0;
};

std::string check_size(std::unique_ptr<DecodeContext> decode) {
  if (!decode) return std::string("no image");
  if (decode->width > 1 << 20) {
    decode.reset();
    return std::string("PNG size too large for int: ") + std::to_string(decode->width) + " by " + std::to_string(decode->height);
  }
  return std::string("ok");
}

int main() {
  std::string s = check_size(std::make_unique<DecodeContext>(DecodeContext{1 << 24, 9}));
  std::printf("%s\n", s.c_str());
}
