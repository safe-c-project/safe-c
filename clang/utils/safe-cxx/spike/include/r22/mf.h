#pragma once
#include <string>
#include <string_view>
#include <vector>
// An owner whose method keeps a view of its argument.
class [[gsl::Owner(char)]] Cache {
  std::vector<std::string_view> keys_;
public:
  void remember(std::string_view k) { keys_.push_back(k); }
  char first() const { return keys_.empty() ? 0 : keys_[0][0]; }
};
