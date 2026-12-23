// A types file repeats the library's declarations. When two parameters of one
// type trade places in the library's header the file still compiles, so the
// names are compared.
// RUN: rm -rf %t && split-file %s %t
// RUN: %clang -fsafe-c -I %t/types -isystem %t/sys -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %t/a.c

//--- sys/box.h
typedef __SIZE_TYPE__ size_t;
int box_seal(const unsigned char *key, const unsigned char *nonce);
int box_open(const unsigned char *nonce, const unsigned char *key);
int box_hash(const unsigned char *data, size_t size);
int box_pad(const unsigned char *__p, size_t __n);
int box_bare(const unsigned char *, const unsigned char *);

//--- types/box.h
#include_next <box.h>
#pragma clang safe_c types
int box_seal(const unsigned char *__counted_by(24) nonce, // expected-error {{'nonce' is parameter 1 here and parameter 2 in the library's own declaration of 'box_seal'}}
             const unsigned char *__counted_by(32) key);
int box_open(const unsigned char *__counted_by(24) nonce,
             const unsigned char *__counted_by(32) key);
int box_hash(const unsigned char *__counted_by(len) in, size_t len);
int box_pad(const unsigned char *__counted_by(n) p, size_t n);
int box_bare(const unsigned char *__counted_by(24) nonce,
             const unsigned char *__counted_by(32) key);

//--- a.c
#include <box.h>
