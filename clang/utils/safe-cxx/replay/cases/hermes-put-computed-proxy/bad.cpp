// project: Hermes
// ref: https://github.com/facebook/hermes/commit/8cb935cd3b2321c46aa6b7ed8454d95c75a7fca0
// cause: CVE-2020-1915: an internal setter found on an array in the prototype chain is applied to a proxy receiver as if it were the array
#include <cstdio>
#include <memory>
#include <string>
#include <vector>

enum class Kind { Array, Proxy };

struct JSObject {
  explicit JSObject(Kind k) : kind(k) {}
  virtual ~JSObject() = default;
  Kind kind = Kind::Array;
};
struct JSArray : JSObject {
  JSArray() : JSObject(Kind::Array) {}
  std::vector<double> elements;
  void set_length(std::size_t n) { elements.resize(n); }
};
struct JSProxy : JSObject {
  JSProxy() : JSObject(Kind::Proxy) {}
  int handler = 0;
};

bool put_length(JSObject &receiver, bool internal_setter, std::size_t length) {
  if (!internal_setter) return false;
  static_cast<JSArray &>(receiver).set_length(length);
  return true;
}

int main() {
  auto array = std::make_unique<JSArray>();
  std::printf("%d\n", put_length(*array, true, 8));
  auto proxy = std::make_unique<JSProxy>();
  std::printf("%d\n", put_length(*proxy, true, 4096));
}
