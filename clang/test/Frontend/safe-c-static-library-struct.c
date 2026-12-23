// A library's own static struct may hold pointers: '_Static' describes it. A
// struct of the program that holds a pointer it could free may not.
// RUN: rm -rf %t && split-file %s %t
// RUN: %clang -fsafe-c -isystem %t/sys -I %t/types -fsyntax-only -Xclang -verify %t/a.c

//--- sys/codec.h
struct codec { const char *name; int id; const struct codec *next; };
const struct codec *codec_find(int id);
int codec_id(const struct codec *c);

//--- types/codec_types.h
#include <codec.h>
#pragma clang safe_c types
const struct codec *_Static _Nullable codec_find(int id);
int codec_id(const struct codec *c __attribute__((noescape)));

//--- a.c
#include "codec_types.h"
#include <safec.h>
struct used { const struct codec *_Static _Nullable c; };
int ok(struct used *u) {
  const struct codec *_Static _Nullable c = codec_find(3);
  u->c = c;
  return c ? codec_id(c) : 0;
}
struct mine { int *_Owned _Nullable p; };
const struct mine *_Static _Nullable bad(void); // expected-error {{a '_Static' result points to nothing that owns memory}}
void param(const struct mine *_Static m);       // expected-error {{a '_Static' parameter points to nothing that owns memory}}
