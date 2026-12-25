// project: Electron
// ref: https://github.com/electron/electron/commit/9f9a5b8b9b702767f07cda5f1c1f6c0d51dde0a6
// cause: CVE-2026-34771: a permission callback refers to the requesting frame, which navigates away before the user answers
#include <cstdio>
#include <functional>
#include <map>
#include <string>

struct Frame {
  std::string origin;
  bool fullscreen = false;
};
struct WebContents {
  std::map<int, Frame> frames;
};

std::function<void(bool)> request_fullscreen(WebContents &contents, int frame_id) {
  Frame &frame = contents.frames.at(frame_id);
  return [&frame](bool granted) {
    frame.fullscreen = granted;
    std::printf("%s\n", frame.origin.c_str());
  };
}

int main() {
  WebContents contents;
  contents.frames.insert_or_assign(1, Frame{std::string("https://a-long-origin.example.org"), false});
  auto answer = request_fullscreen(contents, 1);
  contents.frames.erase(1);
  answer(true);
  std::printf("%zu\n", contents.frames.size());
}
