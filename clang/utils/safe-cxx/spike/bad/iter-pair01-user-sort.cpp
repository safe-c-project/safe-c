// expect: an iterator range whose ends may come from different containers
// A user sort(first, last) whose body may be unchecked, given ends from two vectors.
#include <vector>
void sort(std::vector<int>::iterator begin, std::vector<int>::iterator end);
void func(std::vector<int> vec1, std::vector<int> vec2) {
  sort(vec1.begin(), vec2.end());
}
