// expect: std::reference_wrapper
// Checked code misusing a trusted [[gsl::Owner]] container (include/ownvec.h): ref outlives vec.
#include <ownvec.h>
#include <optional>
#include <functional>
int main() { std::optional<std::reference_wrapper<int>> o; { ownvec<int> v; v.push_back(1); o = v[0]; } return o->get(); }
