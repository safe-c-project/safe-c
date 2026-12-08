// expect: a static or global whose destructor may run user code
// A destructor the user wrote can run at exit and read another static.
#include <string>
struct Logged {
  std::string name;
  ~Logged() {}
};
static const Logged kL{"x"};
int main() { return (int)kL.name.size() - 1; }
