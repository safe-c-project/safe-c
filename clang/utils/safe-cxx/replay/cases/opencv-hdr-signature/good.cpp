// project: OpenCV
// ref: https://github.com/opencv/opencv/pull/10480/commits/4ca89db22dea962690f31c1781bce5937ee91837
// fix: CVE-2017-18009: test the length of the signature that is compared
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

struct HdrDecoder {
  std::string signature = std::string("#?RGBE");
  std::string signature_alt = std::string("#?RADIANCE");

  static bool same(const std::vector<char> &data, const std::string &wanted) {
    for (std::size_t i = 0; i < wanted.size(); i++)
      if (data[i] != wanted[i]) return false;
    return true;
  }

  bool check_signature(const std::vector<char> &data) const {
    if (data.size() >= signature.size() && same(data, signature)) return true;
    return data.size() >= signature_alt.size() && same(data, signature_alt);
  }
};

int main() {
  const HdrDecoder decoder;
  const std::string file = std::string("#?RADIA");
  std::vector<char> header;
  for (char c : file) header.push_back(c);
  header.shrink_to_fit();
  std::printf("%d\n", decoder.check_signature(header));
}
