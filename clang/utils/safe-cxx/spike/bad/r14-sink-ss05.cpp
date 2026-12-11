// expect: an argument that overlaps a mutable reference argument
#include <algorithm>
#include <cstdio>
#include <iterator>
#include <sstream>
#include <string>
#include <vector>
int main() {
  std::stringstream os;
  os << std::string(40, 'a');
  std::string w(500, 'q');
  std::replace_copy(w.begin(), w.end(), std::ostream_iterator<char>(os), 'q',
                    os.view()[0]);
  printf("%zu\n", os.view().size());
}
