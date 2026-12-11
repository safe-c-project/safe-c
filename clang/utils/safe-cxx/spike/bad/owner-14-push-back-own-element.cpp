// expect: an argument that overlaps a mutable reference argument
// Checked code misusing a trusted [[gsl::Owner]] container (include/ownvec.h): push back own element.
#include <ownvec.h>
#include <string>
int main() { ownvec<std::string> v; v.push_back(std::string(50, 'a')); v.push_back(v[0]); v.push_back(v[0]); return int(v[2].size()); }
