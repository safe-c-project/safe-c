// project: Asylo
// ref: https://github.com/google/asylo/commit/6ff3b77ffe110a33a2f93848a6333f33616f02c4
// cause: CVE-2020-8939: the copy is limited by the caller's size and a constant, not by the size of the host's result
#include <algorithm>
#include <cstdio>
#include <span>
#include <string>
#include <vector>

constexpr std::size_t kInet6AddressLength = 46;

std::vector<char> host_inet_ntop(bool truncated) {
  std::vector<char> result;
  for (char c : std::string("192.168.100.200")) result.push_back(c);
  result.push_back('\0');
  if (truncated) result.resize(3);
  result.shrink_to_fit();
  return result;
}

std::size_t inet_ntop(std::span<char> destination, bool truncated) {
  const std::vector<char> result = host_inet_ntop(truncated);
  const std::size_t count = std::min(destination.size(), kInet6AddressLength);
  for (std::size_t i = 0; i < count; i++) destination[i] = result[i];
  return count;
}

int main() {
  std::vector<char> text(16);
  std::printf("%zu\n", inet_ntop(text, false));
  std::vector<char> large(64);
  std::printf("%zu\n", inet_ntop(large, true));
}
