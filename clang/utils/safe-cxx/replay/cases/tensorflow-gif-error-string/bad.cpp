// project: TensorFlow
// ref: https://github.com/tensorflow/tensorflow/commit/c48431588e7cf8aff61d4c299231e3e925144df8
// cause: CVE-2018-7576: the library returns null for an unknown error code and the null is appended to the message
#include <cstdio>
#include <string>

const char *gif_error_string(int code) {
  switch (code) {
  case 101: return "Failed to open given file";
  case 103: return "Data is not in GIF format";
  default: return nullptr;
  }
}

bool decode_gif(const std::string &data, std::string &error) {
  int code = 0;
  if (data.size() < 6) code = 103;
  if (data.size() > 64) code = 0x7f;
  if (code == 0) return true;
  error = std::string("failed to open gif file: ");
  error += gif_error_string(code);
  return false;
}

int main() {
  std::string error;
  decode_gif(std::string("GIF"), error);
  std::printf("%s\n", error.c_str());
  decode_gif(std::string(100, 'g'), error);
  std::printf("%s\n", error.c_str());
}
