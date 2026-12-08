// A string literal that is the only argument for one std::string element is
// copied into it: nothing can dangle (issue #144).
#include <optional>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

std::pair<std::string, std::string> make_pair_lit() {
  return std::pair<std::string, std::string>{"a", "b"};
}

std::pair<std::string, int> make_pair_mixed() {
  return std::pair<std::string, int>{"a", 1};
}

std::unordered_map<std::string, std::string> make_map_lit() {
  return std::unordered_map<std::string, std::string>{{"a", "b"}};
}

std::optional<std::string> make_opt_lit() {
  return std::optional<std::string>{"a"};
}

std::vector<std::string> make_vec_emplace() {
  std::vector<std::string> v;
  v.emplace_back("a");
  v.emplace(v.begin(), "b");
  return v;
}

std::unordered_map<std::string, std::string> make_map_try_emplace() {
  std::unordered_map<std::string, std::string> m;
  m.try_emplace("a", "b");
  return m;
}

int main() {
  return make_pair_lit().first.size() + make_pair_mixed().second +
                 make_map_lit().size() + make_opt_lit()->size() +
                 make_vec_emplace().size() + make_map_try_emplace().size() ==
                 8
             ? 0
             : 1;
}
