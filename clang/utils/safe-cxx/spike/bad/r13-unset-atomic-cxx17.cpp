// flags: -std=c++17
// expect: field 'n' has no default value; a constructor that forgets it leaves garbage there
#include <atomic>
#include <array>
#include <cstdio>
#include <memory>
#include <optional>
#include <string>
#include <vector>
struct Job { std::atomic<long long> n; Job() {} };
struct Kob { std::array<std::atomic<int>, 4> n; std::string s; Kob() {} };
int main() {
  std::optional<Job> j;
  j.emplace();
  j->n.store(123456789);
  j.reset();
  j.emplace();
  printf("%lld\n", (long long)j->n.load());
  std::optional<Kob> k;
  k.emplace();
  k->n[2].store(987654);
  k.reset();
  k.emplace();
  printf("%d\n", k->n[2].load());
}
