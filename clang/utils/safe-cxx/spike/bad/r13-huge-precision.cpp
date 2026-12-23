// expect: a stream precision that is not a constant of at most 1000 is not allowed in Safe C++; a huge one overruns the 
#include <iomanip>
#include <sstream>
int main() {
  std::ostringstream os;
  os << std::fixed << std::setprecision(2147483647) << 1.5;
  return (int)os.str().size();
}
