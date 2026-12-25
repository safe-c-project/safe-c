// project: WebKit
// ref: https://github.com/WebKit/WebKit/commit/576ee4a20b0e79ffd48d34c6f3b3b03bd999db94
// fix: lock, and answer the question under the lock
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
  bool supports(std::string type) {
    std::scoped_lock lock(mutex_);
    return supported_.contains(type);
  }

private:
  std::mutex mutex_;
  std::set<std::string> supported_;
};

int main() {
  MimeTypeCache cache;
  cache.reload(std::string("video/mp4; codecs=\"avc1.42E01E, mp4a.40.2\""));
  bool before = cache.supports(std::string("video/mp4; codecs=\"avc1.42E01E, mp4a.40.2\""));
  cache.reload(std::string("video/webm; codecs=\"vp9, opus and more\""));
  std::printf("%d\n", before ? 1 : 0);
}
