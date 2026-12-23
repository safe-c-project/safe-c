// expect: field 'timeout' has no default value; a constructor that forgets it leaves garbage there
#include <chrono>
#include <cstdio>
#include <vector>
struct Job {
  std::chrono::seconds timeout;
  Job() {}
  explicit Job(std::chrono::seconds t) : timeout(t) {}
};
int main() {
  std::vector<Job> v;
  v.emplace_back(std::chrono::seconds(123456789));
  v.pop_back();
  v.emplace_back();
  printf("%lld\n", (long long)v[0].timeout.count());
}
