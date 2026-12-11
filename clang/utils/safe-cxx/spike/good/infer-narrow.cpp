// pick returns a, so a temporary passed as b is fine once its contract is inferred.
#include <string>
const std::string &pick(const std::string &a, const std::string &b) { return a; }
int main() {
  std::string keep = "x";
  const std::string &r = pick(keep, std::string("tmp"));
  return (int)r.size();
}
