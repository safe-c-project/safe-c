// project: SerenityOS
// ref: https://github.com/SerenityOS/serenity/commit/db34ee357d0a2abd5ae4adca954d82cf79e850ec
// cause: a returned reference to a cached suggestion is overwritten by the next attempt
#include <cstdio>
#include <string>
#include <string_view>
#include <vector>

class SuggestionManager {
public:
  void add(std::string s) { suggestions_.push_back(std::move(s)); }
  const std::string &suggest() {
    last_shown_ = suggestions_.at(next_);
    next_ = (next_ + 1) % suggestions_.size();
    return last_shown_;
  }

private:
  std::vector<std::string> suggestions_;
  std::size_t next_ = 0;
  std::string last_shown_;
};

int main() {
  SuggestionManager m;
  m.add(std::string("Build/lagom-with-a-long-directory-name"));
  m.add(std::string("Build/x86_64-with-a-much-longer-directory-name-than-the-other-one-so-it-reallocates"));
  std::string_view shown = m.suggest();
  std::string next(m.suggest());
  std::size_t dashes = 0;
  for (char c : shown)
    if (c == '-') ++dashes;
  std::printf("%zu %zu\n", dashes, next.size());
}
