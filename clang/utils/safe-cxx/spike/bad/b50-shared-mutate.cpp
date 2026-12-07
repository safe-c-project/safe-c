// expect: changing an object shared through std::shared_ptr
#include <algorithm>
#include <initializer_list>
#include <map>
#include <memory>
#include <string>
#include <vector>
void f(std::shared_ptr<std::vector<int>> p) { p->push_back(1); }
