// What safe-c-link-check reads its records from, and what the stamp says.
// REQUIRES: x86-registered-target, aarch64-registered-target
// RUN: rm -rf %t && split-file %s %t && cd %t

// DEFINE: %{triple} = x86_64-linux-gnu
// DEFINE: %{cc} = %clang -target %{triple} -fsafe-c -fsafe-c-link-records -ffreestanding -nostdinc -c
// The one symbol an object needs from the stamp.
// DEFINE: %{needs} = llvm-nm -u -j

// RUN: %{cc} def.c use.c bad.c

// An archive's members, a thin archive's too.
// RUN: llvm-ar rc lib.a def.o && llvm-ar rcT thin.a def.o && llvm-ar rc bad.a def.o bad.o
// RUN: safe-c-link-check -o a.s use.o lib.a
// RUN: safe-c-link-check -o thin.s use.o thin.a && diff a.s thin.s
// RUN: not safe-c-link-check -o b.s bad.a 2>&1 | FileCheck --check-prefix=BAD %s
// BAD: error: def.c and bad.c define struct P differently and pass it between them

// Several blocks in one section, as 'ld -r' leaves them, padded or not.
// RUN: llvm-objcopy --dump-section=.safec.link=def.rec def.o
// RUN: llvm-objcopy --dump-section=.safec.link=use.rec use.o
// RUN: llvm-objcopy --dump-section=.safec.link=bad.rec bad.o
// RUN: cat use.rec def.rec > both.rec && llvm-objcopy --update-section=.safec.link=both.rec use.o both.o
// RUN: safe-c-link-check -o both.s both.o && diff a.s both.s
// RUN: printf '\0\0\0' > zeros && cat use.rec zeros def.rec zeros > pad.rec && llvm-objcopy --update-section=.safec.link=pad.rec use.o pad.o
// RUN: safe-c-link-check -o pad.s pad.o && diff a.s pad.s
// RUN: cat def.rec bad.rec > mixed.rec && llvm-objcopy --update-section=.safec.link=mixed.rec use.o mixed.o
// RUN: not safe-c-link-check -o m.s mixed.o 2>&1 | FileCheck --check-prefix=BAD %s

// The same object twice, and inputs that are no objects or have no records.
// RUN: %clang -target x86_64-linux-gnu -c plain/plain.c -o plain.o
// RUN: safe-c-link-check -o twice.s use.o def.o lib.a def.o plain.o use.c && diff a.s twice.s
// RUN: safe-c-link-check -o none.s plain.o
// RUN: not safe-c-link-check -o none.s use.o missing.o 2>&1 | FileCheck --check-prefix=MISSING %s
// RUN: not ls none.s
// MISSING: error: 'missing.o':

// The stamp defines what the objects need.
// RUN: %{needs} use.o def.o | grep -o '__safec_link_checked.*' | sort > needed
// RUN: count 2 < needed
// RUN: %clang -target x86_64-linux-gnu -c a.s -o a.o
// RUN: llvm-nm -g --defined-only -j a.o | sort | diff needed -
// RUN: safe-c-link-check --format=args -o args use.o def.o
// RUN: sed -e 's/^--defsym=//' -e 's/=0$//' args | sort | diff needed -

// But not what a file needs after a change to its types.
// RUN: mkdir changed && cp changed-def.c changed/def.c && cd changed && %{cc} def.c && cd ..
// RUN: %{needs} changed/def.o | grep -o '__safec_link_checked.*' > stale
// RUN: count 1 < stale
// RUN: not grep -f stale needed

// The same for Mach-O.
// REDEFINE: %{triple} = arm64-apple-macos
// RUN: mkdir macho && cp def.c use.c macho && cd macho && %{cc} def.c use.c
// RUN: llvm-ar rc lib.a def.o
// RUN: safe-c-link-check -o a.s use.o lib.a
// RUN: %clang -target arm64-apple-macos -c a.s -o a.o
// RUN: %{needs} use.o def.o | grep -o '___safec_link_checked.*' | sort > needed
// RUN: count 2 < needed
// RUN: llvm-nm -g --defined-only -j a.o | sort | diff needed -
// RUN: not safe-c-link-check --format=args -o args use.o def.o 2>&1 | FileCheck --check-prefix=ARGS %s
// ARGS: error: --format=args is for ELF linkers

//--- def.c
struct P { int x; };
int f(struct P *p) { return p->x; }

//--- use.c
struct P { int x; };
int f(struct P *p);
int g(struct P *p) { return f(p); }

//--- bad.c
struct P { long x; long y; };
int f(struct P *p);
int h(struct P *p) { return f(p); }

//--- changed-def.c
struct P { int x; int y; };
int f(struct P *p) { return p->x; }

//--- plain/plain.c
int plain(void) { return 1; }
