// expect: a constant index outside the table
// A constant index one past the end of a const table.
static constexpr char hexDigits[] = "0123456789abcdef";
int main() { return hexDigits[17]; }
