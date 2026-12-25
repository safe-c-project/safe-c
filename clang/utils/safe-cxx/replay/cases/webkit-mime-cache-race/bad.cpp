// project: WebKit
// ref: https://github.com/WebKit/WebKit/commit/576ee4a20b0e79ffd48d34c6f3b3b03bd999db94
// cause: a getter hands out a reference to a set another thread changes
#include <cstdio>
#include <mutex>
#include <set>
#include <string>
#include <thread>

class MimeTypeCache {
public:
  void reload(std::string type) {
    std::scoped_lock lock(mutex_);
    supported_.clear();
    supported_.insert(std::move(type));
  }
  const std::set<std::string> &supported() const { return supported_; }

private:
  std::mutex mutex_;
  std::set<std::string> supported_;
};

int main() {
  MimeTypeCache cache;
  cache.reload(std::string("video/mp4; codecs=\"avc1.42E01E, mp4a.40.2\""));
  for (const std::string &type : cache.supported()) {
    std::thread([&cache] { cache.reload(std::string("video/webm; codecs=\"vp9, opus and more\"")); }).join();
    std::printf("%s\n", type.c_str());
  }
}
