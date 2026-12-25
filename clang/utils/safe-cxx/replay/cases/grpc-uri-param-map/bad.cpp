// project: gRPC
// ref: https://github.com/grpc/grpc/commit/adbc065e138fcd9205b80f03f306b28f4ded563c
// cause: assignment replaces the strings but leaves old string_view map entries that point into them
#include <cstdio>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

using Pairs = std::vector<std::pair<std::string, std::string>>;

std::size_t longest(const std::vector<std::string_view> &keys) {
  std::size_t n = 0;
  for (std::string_view k : keys)
    for (char c : k)
      if (c != '-') ++n;
  return n;
}

int main() {
  Pairs pairs;
  pairs.push_back({std::string("target-authority-override-key"), std::string("a")});
  std::vector<std::string_view> index;
  for (const auto &p : pairs) index.push_back(p.first);
  std::printf("%zu\n", longest(index));

  Pairs next;
  next.push_back({std::string("load-balancing-policy-override-key"), std::string("b")});
  pairs = std::move(next);
  for (const auto &p : pairs) index.push_back(p.first);
  std::printf("%zu\n", longest(index));
}
