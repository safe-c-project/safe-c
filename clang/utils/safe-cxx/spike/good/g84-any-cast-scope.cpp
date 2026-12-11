#include <any>
#include <string>
int main() {
  int n = 0;
  {
    std::any a = std::string(64, 'a');
    const std::string &r = std::any_cast<const std::string &>(a);
    n = r[3];
  }
  return n;
}
