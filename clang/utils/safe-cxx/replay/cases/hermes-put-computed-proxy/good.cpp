// project: Hermes
// ref: https://github.com/facebook/hermes/commit/8cb935cd3b2321c46aa6b7ed8454d95c75a7fca0
// fix: CVE-2020-1915: handle a proxy receiver first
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
  if (receiver.kind == Kind::Proxy) return false; // the proxy defines its own property
  static_cast<JSArray &>(receiver).set_length(length);
  return true;
}

int main() {
  auto array = std::make_unique<JSArray>();
  std::printf("%d\n", put_length(*array, true, 8));
  auto proxy = std::make_unique<JSProxy>();
  std::printf("%d\n", put_length(*proxy, true, 4096));
}
