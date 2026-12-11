// std::condition_variable in a monitor, a wait whose result is used, a thread
// lambda that copies a const& parameter, and string literals as format
// arguments.
// run:
#include <chrono>
#include <condition_variable>
#include <mutex>
#include <print>
#include <stop_token>
#include <string>
#include <thread>
#include <vector>

class Gate {
public:
  void open() {
    std::scoped_lock l(mu_);
    open_ = true;
    cv_.notify_all();
  }
  void wait() {
    std::unique_lock l(mu_);
    while (!open_)
      cv_.wait(l);
  }
  bool wait_ms(int ms) {
    std::unique_lock l(mu_);
    return cv_.wait_for(l, std::chrono::milliseconds(ms), [this] { return open_; });
  }

private:
  std::mutex mu_;
  std::condition_variable cv_;
  bool open_ = false;
};

class Sleeper {
public:
  bool sleep(std::stop_token st, int ms) {
    std::unique_lock l(mu_);
    bool stopped = cv_.wait_for(l, st, std::chrono::milliseconds(ms), [this] { return never_; });
    return stopped;
  }
  bool sleep_if(std::stop_token st, int ms) {
    std::unique_lock l(mu_);
    if (cv_.wait_for(l, st, std::chrono::milliseconds(ms), [this] { return never_; }))
      return true;
    return false;
  }

private:
  std::mutex mu_;
  std::condition_variable_any cv_;
  bool never_ = false;
};

size_t count_in_thread(const std::vector<std::string> &names) {
  std::jthread t([names] { std::println("thread sees {} names", names.size()); });
  return names.size();
}

int main() {
  Gate g;
  bool early = g.wait_ms(1);
  g.open();
  g.wait();
  bool later = g.wait_ms(1);
  Sleeper s;
  bool slept = s.sleep(std::stop_token(), 1) || s.sleep_if(std::stop_token(), 1);
  std::vector<std::string> names{std::string("a"), std::string("b")};
  size_t n = count_in_thread(names);
  bool up = later && !early && !slept;
  std::println("{} {} {}", "state", up ? "up" : "down", n);
  std::string line = std::format("{:>6}|{}", "name", "status");
  return up && n == 2 && line == "  name|status" ? 0 : 1;
}
