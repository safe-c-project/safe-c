// project: Electron
// ref: https://github.com/electron/electron/commit/9f9a5b8b9b702767f07cda5f1c1f6c0d51dde0a6
// fix: keep the frame's id and look it up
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

std::function<void(WebContents &, bool)> request_fullscreen(int frame_id) {
  return [frame_id](WebContents &contents, bool granted) {
    if (!contents.frames.contains(frame_id)) return;
    contents.frames.at(frame_id).fullscreen = granted;
    std::printf("%s\n", contents.frames.at(frame_id).origin.c_str());
  };
}

int main() {
  WebContents contents;
  contents.frames.insert_or_assign(1, Frame{std::string("https://a-long-origin.example.org"), false});
  auto answer = request_fullscreen(1);
  contents.frames.erase(1);
  answer(contents, true);
  std::printf("%zu\n", contents.frames.size());
}
