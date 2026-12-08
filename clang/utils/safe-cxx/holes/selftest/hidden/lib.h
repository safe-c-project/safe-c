#pragma clang system_header
inline int *leak() { static int x; return &x; }
