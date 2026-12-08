namespace lib {
template <class T> class Vec { T *p_; };
class View { const char *p_; public: unsigned size() const { return 0; } };
class Plain { int x; };
}
