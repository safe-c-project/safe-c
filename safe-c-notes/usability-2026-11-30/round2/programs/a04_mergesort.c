/* Merge sort on a singly linked list of owned nodes. */
#include <stdio.h>
#include <stdlib.h>

struct node { int v; struct node *_Owned _Nullable next; };

static void list_free(struct node *_Owned _Nullable n) {
  while (n) {
    struct node *_Owned _Nullable next = _Take(n->next);
    free(n);
    n = next;
  }
}

static struct node *_Owned _Nullable push(struct node *_Owned _Nullable head, int v) {
  struct node *_Owned _Nullable n = calloc(1, sizeof *n);
  if (!n) {
    list_free(head);
    return NULL;
  }
  n->v = v;
  n->next = head;
  return n;
}

/* Cuts the list after its first half and returns the second half. */
static struct node *_Owned _Nullable split(struct node *head) {
  struct node *_Nullable slow = head;
  const struct node *_Nullable fast = head->next;
  while (fast && fast->next) {
    fast = fast->next->next;
    if (slow && slow->next)
      slow = slow->next;
  }
  if (!slow)
    return NULL;
  return _Take(slow->next);
}

static struct node *_Owned _Nullable merge(struct node *_Owned _Nullable a, struct node *_Owned _Nullable b) {
  struct node *_Owned _Nullable head = NULL;
  struct node *_Nullable tail = NULL;
  while (a && b) {
    struct node *_Owned _Nullable pick;
    if (a->v <= b->v) {
      pick = a;
      a = _Take(pick->next);
    } else {
      pick = b;
      b = _Take(pick->next);
    }
    if (!head) {
      head = pick;
      tail = head;
    } else if (tail) {
      list_free(_Take(tail->next)); /* always empty: pick->next was taken */
      tail->next = pick;
      tail = tail->next;
    } else {
      list_free(pick); /* cannot happen: tail is set with head */
    }
  }
  struct node *_Owned _Nullable rest = a;
  if (!rest)
    rest = b;
  else
    list_free(b); /* empty: the loop ends when one list does */
  if (!head)
    return rest;
  if (tail) {
    list_free(_Take(tail->next));
    tail->next = rest;
  } else {
    list_free(rest);
  }
  return head;
}

static struct node *_Owned _Nullable sort(struct node *_Owned _Nullable head) {
  if (!head || !head->next)
    return head;
  struct node *_Owned _Nullable second = split(head);
  return merge(sort(head), sort(second));
}

int main(void) {
  static const int values[] = {5, 3, 9, 1, 4, 8, 2, 7, 6, 0, 3};
  struct node *_Owned _Nullable list = NULL;
  for (size_t i = 0; i < sizeof values / sizeof values[0]; i++) {
    list = push(list, values[i]);
    if (!list)
      return 1;
  }
  list = sort(list);
  int ok = 1, prev = -1, count = 0;
  for (const struct node *_Nullable n = list; n; n = n->next) {
    printf("%d ", n->v);
    if (n->v < prev)
      ok = 0;
    prev = n->v;
    count++;
  }
  printf("\n");
  list_free(list);
  return ok && count == 11 ? 0 : 1;
}
