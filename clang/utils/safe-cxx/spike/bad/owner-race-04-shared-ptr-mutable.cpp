// expect: changing an object shared through std::shared_ptr
// Checked code misusing a trusted [[gsl::Owner]] container (include/ownvec.h): shared ptr mutable.
#include <ownvec.h>
#include <memory>
#include <thread>
int main() { auto p = std::make_shared<ownvec<int>>(); { std::jthread t([p] { for (int i = 0; i < 1000; ++i) p->push_back(i); }); for (int i = 0; i < 1000; ++i) p->push_back(i); } return int(p->size() & 1); }
