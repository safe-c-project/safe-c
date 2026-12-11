// The SharedCounter of #180 written with safe::synchronized<T> instead of a
// raw std::shared_mutex: a reader can only get const int&.
// run:
#include <safe/synchronized.hpp>
#include <memory>
#include <string>
#include <thread>

class SharedCounter {
  safe::synchronized<int> value_;

public:
  int read() const { return value_.read().get(); }
  void write(int next) const { value_.write().get() = next; }
};

std::size_t name_length(const safe::synchronized<std::string> &g) {
  auto r = g.read();
  const std::string &s = r.get();
  return s.size();
}

int main() {
  auto c = std::make_shared<const SharedCounter>();
  {
    std::jthread t([c] { c->write(42); });
  }
  safe::synchronized<std::string> name(std::string("abc"));
  {
    auto w = name.write();
    w.get() += "d";
  }
  return c->read() == 42 && name_length(name) == 4 ? 0 : 1;
}
