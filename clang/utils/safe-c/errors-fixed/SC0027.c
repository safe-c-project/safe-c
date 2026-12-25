// why: A caller that sees only the first declaration doesn't know that it must hold `lock`. Put the annotation on every declaration, or declare the function once.
struct _Capability("mutex") mtx {
  int state;
};
extern struct mtx lock;
void bump(void) _Requires(&lock);
