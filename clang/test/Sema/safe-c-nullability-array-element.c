// A null test of a field reached through an array element, d->a[i].z, is
// remembered like one of d->p, while the index is a local the flow sees
// change (or a literal). Found porting SQLite (db->aDb[i].zDbSName).
// RUN: %clang_cc1 -fsyntax-only -fsafe-c -fbounds-safety -fnullability-safety \
// RUN:   -fnullability-default=nonnull -include safec.h -verify %s

struct C { const char *_Nullable _Static z; const char *_Nullable _Static w; };
struct D { struct C *_Static __counted_by(n) a; int n; };
void usez(const char *z);
void bump(int *i);
_Thread_local int gi;

// expected-note@* 0+ {{add a null check}}

void tested(struct D *d, int i) {
  if (d->a[i].z)
    usez(d->a[i].z);
}

void trapped(struct D *d, int i) {
  if (!d->a[i].z)
    __builtin_trap();
  usez(d->a[i].z);
}

void literal(struct D *d) {
  if (d->a[0].z && d->a[1].w)
    usez(d->a[0].z), usez(d->a[1].w);
}

void loop(struct D *d) {
  for (int i = 0; i < d->n; i++)
    if (d->a[i].z)
      usez(d->a[i].z);
}

void local_array(int i) {
  struct C arr[4] = {};
  if (arr[i].z)
    usez(arr[i].z);
}

void other_element_kept(struct D *d, int i, int j) {
  if (d->a[i].z) {
    d->a[j].w = 0;
    usez(d->a[i].z);
  }
}

void index_incremented(struct D *d, int i) {
  if (d->a[i].z) {
    i++;
    usez(d->a[i].z); // expected-error {{passing nullable pointer to nonnull parameter}}
  }
}

void index_assigned(struct D *d, int i, int j) {
  if (d->a[i].z) {
    i = j;
    usez(d->a[i].z); // expected-error {{passing nullable pointer to nonnull parameter}}
  }
}

void other_index(struct D *d, int i, int j) {
  if (d->a[i].z)
    usez(d->a[j].z); // expected-error {{passing nullable pointer to nonnull parameter}}
}

void store_other_index(struct D *d, int i, int j) {
  if (d->a[i].z) {
    d->a[j].z = 0;
    usez(d->a[i].z); // expected-error {{passing nullable pointer to nonnull parameter}}
  }
}

void store_element(struct D *d, int i, int j, struct C c) {
  if (d->a[i].z) {
    d->a[j] = c;
    usez(d->a[i].z); // expected-error {{passing nullable pointer to nonnull parameter}}
  }
}

void store_through_pointer_path(struct D *d, int i) {
  if (d->a[i].z) {
    d->a->z = 0;
    usez(d->a[i].z); // expected-error {{passing nullable pointer to nonnull parameter}}
  }
}

void root_reassigned(struct D *d, struct D *e, int i) {
  if (d->a[i].z) {
    d = e;
    usez(d->a[i].z); // expected-error {{passing nullable pointer to nonnull parameter}}
  }
}

void index_escapes(struct D *d, int i) {
  if (d->a[i].z) {
    bump(&i);
    usez(d->a[i].z); // expected-error {{passing nullable pointer to nonnull parameter}}
  }
}

void index_escapes_fnptr(struct D *d, int i, void (*fp)(int *)) {
  if (d->a[i].z) {
    fp(&i);
    usez(d->a[i].z); // expected-error {{passing nullable pointer to nonnull parameter}}
  }
}

void volatile_index(struct D *d, volatile int i) {
  if (d->a[i].z)
    usez(d->a[i].z); // expected-error {{passing nullable pointer to nonnull parameter}}
}

void global_index(struct D *d) {
  if (d->a[gi].z)
    usez(d->a[gi].z); // expected-error {{passing nullable pointer to nonnull parameter}}
}

void computed_index(struct D *d, int i) {
  if (d->a[i + 1].z)
    usez(d->a[i + 1].z); // expected-error {{passing nullable pointer to nonnull parameter}}
}

void back_edge(struct D *d, int i) {
  if (!d->a[i].z)
    return;
  for (; i < d->n; i++)
    usez(d->a[i].z); // expected-error {{passing nullable pointer to nonnull parameter}}
}

void goto_around(struct D *d, int i) {
  if (!d->a[i].z)
    goto out;
  usez(d->a[i].z);
out:
  usez(d->a[i].z); // expected-error {{passing nullable pointer to nonnull parameter}}
}

void local_array_store(int i, int j, struct C c) {
  struct C arr[4] = {};
  if (arr[i].z) {
    arr[j] = c;
    usez(arr[i].z); // expected-error {{passing nullable pointer to nonnull parameter}}
  }
}

void alias_to_element(struct D *d, int i) {
  struct C *pc = &d->a[i];
  if (d->a[i].z) {
    pc->z = 0;
    usez(d->a[i].z); // expected-error {{passing nullable pointer to nonnull parameter}}
  }
}

void alias_struct(struct D *d, struct D *e, int i) {
  if (d->a[i].z) {
    e->a[i].z = 0;
    usez(d->a[i].z); // expected-error {{passing nullable pointer to nonnull parameter}}
  }
}

void alias_whole_element(struct D *d, int i, struct C c) {
  struct C *pc = &d->a[i];
  if (d->a[i].z) {
    *pc = c;
    usez(d->a[i].z); // expected-error {{passing nullable pointer to nonnull parameter}}
  }
}
