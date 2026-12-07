// expect: temporary object does not live long enough
// pick returns a; a temporary passed as a still dangles.
#include <string>
const std::string &pick(const std::string &a, const std::string &b) { return a; }
int main() {
  std::string keep = "x";
  const std::string &r = pick(std::string("tmp"), keep);
  return (int)r.size();
}
