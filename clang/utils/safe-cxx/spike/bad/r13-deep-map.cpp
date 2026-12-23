// expect: 'v' points into 'm', which a later call may move or free before 'v' is used
#include <algorithm>
#include <array>
#include <cstdio>
#include <deque>
#include <functional>
#include <list>
#include <map>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <variant>
#include <vector>
static constexpr char L[] = "a long string that lives on the heap, not inline";
int main() { std::map<std::string, std::vector<std::vector<std::string>>> m; m["a"].resize(1); m["a"][0].resize(1, std::string(L)); std::string &s = m["a"][0][0]; std::string_view v = s; s = std::string(L) + "longer"; std::printf("%c\n", v[0]); }
