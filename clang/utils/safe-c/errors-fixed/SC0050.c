// why: The functions that own a `_Private` struct keep its fields consistent, and a change from outside could break that. Call them instead.
struct _Private account {
  int balance;
};
int account_balance(struct account *a);
int f(struct account *a) {
  return account_balance(a);
}
