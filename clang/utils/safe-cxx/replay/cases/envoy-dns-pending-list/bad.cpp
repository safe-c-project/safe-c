// project: Envoy
// ref: https://github.com/envoyproxy/envoy/security/advisories/GHSA-g9vw-6pvx-7gmw
// cause: CVE-2025-54588: a completion callback starts or removes pending resolutions while the loop walks the pending list
#include <cstdio>
#include <functional>
#include <string>
#include <utility>
#include <vector>

struct DnsCache;
struct Pending {
  std::string host;
  std::function<void(DnsCache &, int)> on_complete;
};
struct DnsCache {
  std::vector<Pending> pending;
  int completed = 0;

  void resolve(Pending p) { pending.push_back(std::move(p)); }
  void run_callbacks(int status) {
    for (const Pending &p : pending) {
      p.on_complete(*this, status);
      std::printf("resolved %s\n", p.host.c_str());
      ++completed;
    }
    pending.clear();
  }
};

int main() {
  DnsCache cache;
  cache.resolve(Pending{std::string("first.example.internal.service.cluster"), [](DnsCache &c, int) {
                          c.resolve(Pending{std::string("second.example.internal.service.cluster"),
                                            [](DnsCache &, int status) { std::printf("status %d\n", status); }});
                        }});
  cache.run_callbacks(0);
  cache.run_callbacks(0);
  std::printf("%d\n", cache.completed);
}
