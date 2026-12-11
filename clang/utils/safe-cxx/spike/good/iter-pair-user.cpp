// A user function taking a range, given both ends of one container; and one
// taking two iterators of different types.
#include <string>
#include <vector>
void sort(std::vector<int>::iterator begin, std::vector<int>::iterator end);
int count_until(std::vector<int>::const_iterator it, std::string::const_iterator s);
void func(std::vector<int> &vec1, const std::vector<int> &vec2, const std::string &s) {
  sort(vec1.begin(), vec1.end());
  count_until(vec2.begin(), s.begin());
}
int main() {}
