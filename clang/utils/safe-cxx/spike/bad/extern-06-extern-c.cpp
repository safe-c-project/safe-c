// expect: a mutable global or static variable
// extern "C" declarations, alone and in a block.
extern "C" int g_flag;
extern "C" {
extern int g_other;
}
int main() { g_flag = 1; g_other = 2; return g_flag + g_other; }
