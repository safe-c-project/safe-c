// A virtual base must be __unsafe too.
struct Common {
  virtual ~Common() = default;
  int id = 0;
};
class __unsafe Part : public virtual Common {};
int main() {
  Part p;
  return p.id;
}
