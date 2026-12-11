// expect: a C-style cast to a pointer or reference type
// The pointer is const but what it points to is not: a write through it
// changes the literal, which lives in read-only memory.
#include <string>
char* const kMsg = (char*)"bad file";
int main() {
  *kMsg = 'B';
  std::string s(kMsg);
  return (int)s.size();
}
