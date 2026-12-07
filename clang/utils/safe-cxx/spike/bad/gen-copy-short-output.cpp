// expect: an algorithm writing through a plain output iterator
// mix type=vvi op=copy containers=XXY
#include <algorithm>
#include <cstdio>
#include <vector>
int main() {
  std::vector<std::vector<int>> X = {{1, 2, 3, 4, 5, 6, 7, 8},
                                     {9, 10, 11, 12, 13, 14, 15, 16},
                                     {17, 18, 19, 20}};
  std::vector<std::vector<int>> Y = {{99, 98}};
  std::copy(X.begin(), X.end(), Y.begin());
  std::printf("%zu\n", (size_t)X.size());
  std::printf("%zu\n", (size_t)Y.size());
  return 0;
}
