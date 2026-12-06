// A static member pointer declared in the class, defined elsewhere.
struct Registry { static Registry *const self; int x = 0; };
int main() { return Registry::self->x; }
