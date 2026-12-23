// expect: this iterator may not come from the container the call works on; the call could walk past that container's end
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
int main(int argc, char **) { std::vector<int> v(3, 1), w(3, 2); auto &r = argc > 0 ? w : v; r.erase(v.begin()); std::printf("%zu\n", r.size()); }
