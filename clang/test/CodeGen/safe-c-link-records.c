// With -fsafe-c-link-records the types a file shares are lines in a section,
// which safe-c-link-check reads (clang/test/SafeCLinkCheck), and the only
// symbol they add is the one its stamp defines.
// RUN: rm -rf %t && split-file %s %t
// RUN: %clang -target x86_64-linux-gnu -fsafe-c -fsafe-c-link-records -mllvm -safe-c-ownership=false -ffreestanding -nostdinc -isystem %t/sys -S -emit-llvm %t/a.c -o %t/elf.ll
// RUN: %clang -target arm64-apple-macos -fsafe-c -fsafe-c-link-records -mllvm -safe-c-ownership=false -ffreestanding -nostdinc -isystem %t/sys -S -emit-llvm %t/a.c -o %t/macho.ll
// RUN: FileCheck --check-prefixes=IR,ELF --implicit-check-not=__safec_type_differs --implicit-check-not=__safec_tag --implicit-check-not=__safec_node --implicit-check-not=__safec_opaque_struct_check %s < %t/elf.ll
// RUN: FileCheck --check-prefixes=IR,MACHO --implicit-check-not=__safec_type_differs --implicit-check-not=__safec_tag --implicit-check-not=__safec_node --implicit-check-not=__safec_opaque_struct_check %s < %t/macho.ll
// RUN: grep -c '^@"\?__safec_link_checked' %t/elf.ll | FileCheck --check-prefix=ONE %s
// ONE: {{^1$}}

// IR-DAG: @__safec_link_checked.[[H:[0-9A-F]+]] = external constant i8
// ELF-DAG: @__safec_link_records = private constant [{{[0-9]+}} x i8] c"T [[H]] {{.*}}a.c\0A{{.*}}E\0A", section ".safec.link", no_sanitize_address, no_sanitize_hwaddress, align 1
// MACHO-DAG: @__safec_link_records = private constant [{{[0-9]+}} x i8] c"T [[H]] {{.*}}a.c\0A{{.*}}E\0A", section "__DATA,__safec_link", no_sanitize_address, no_sanitize_hwaddress, align 1
// IR-DAG: @__safec_sig_ref = private constant ptr @__safec_link_checked.[[H]]
// IR-DAG: @llvm.used = appending global [{{[0-9]+}} x ptr] [{{.*}}ptr @__safec_link_records, ptr @__safec_sig_ref

// The records themselves.
// RUN: %clang -target x86_64-linux-gnu -fsafe-c -fsafe-c-link-records -mllvm -safe-c-ownership=false -ffreestanding -nostdinc -isystem %t/sys -c %t/a.c -o %t/a.o
// RUN: llvm-objcopy --dump-section=.safec.link=%t/a.rec %t/a.o
// RUN: FileCheck --check-prefix=REC --match-full-lines --strict-whitespace '--implicit-check-not={{vouched|failed|unused|libfn}}' %s < %t/a.rec
//      REC:T {{[0-9A-F]+}} {{.*}}a.c
// A complete array also answers a file that declares it without a size, and a
// struct variable a file that only declares the struct.
// REC-NEXT:D sized [[SIZED:[0-9A-F]+]]
// REC-NEXT:D sized {{[0-9A-F]+}}
// REC-NEXT:D var {{[0-9A-F]+}} leaf
// REC-NEXT:D var {{[0-9A-F]+}} leaf
// REC-NEXT:D run {{[0-9A-F]+}} outer opaque typedef:td sys
// REC-NEXT:U takes_opaque {{[0-9A-F]+}} opaque
// REC-NEXT:U callback {{[0-9A-F]+}} outer inner
// REC-NEXT:U takes_typedef {{[0-9A-F]+}} typedef:td color
// REC-NEXT:U takes_scoped {{[0-9A-F]+}} outer#2
// REC-NEXT:U takes_system {{[0-9A-F]+}} sys
// REC-NEXT:U takes_atomic {{[0-9A-F]+}} opaque
// REC-NEXT:S leaf {{[0-9A-F]+}}
// 'held' is inside 'outer', and so is what it names.
// REC-NEXT:S outer {{[0-9A-F]+}} outer held opaque inner viafn
// REC-NEXT:S opaque -
// REC-NEXT:S typedef:td {{[0-9A-F]+}}
// A system header's struct is trusted, except that a macro can set its size.
// REC-NEXT:S sys {{[0-9A-F]+}}
// REC-NEXT:S held {{[0-9A-F]+}} opaque
// REC-NEXT:S inner {{[0-9A-F]+}} leaf
// REC-NEXT:S viafn -
// REC-NEXT:S color {{[0-9A-F]+}}
// REC-NEXT:S outer#2 {{[0-9A-F]+}}
// REC-NEXT:E

// A file that trusts what it uses still says what it defines.
// RUN: %clang -target x86_64-linux-gnu -fsafe-c -fsafe-c-link-records -mllvm -safe-c-ownership=false -fno-safe-c-link-check -ffreestanding -nostdinc -isystem %t/sys -S -emit-llvm %t/a.c -o - | FileCheck --check-prefix=TRUST %s
// TRUST: @__safec_link_records = {{.*}}\0AD run {{[0-9A-F]+}} outer opaque typedef:td sys\0AS {{.*}}\0AE\0A"

// RUN: %clang -target x86_64-linux-gnu -fsafe-c -fsafe-c-link-records -mllvm -safe-c-ownership=false -fno-strict-aliasing -ffreestanding -nostdinc -isystem %t/sys -S -emit-llvm %t/a.c -o - | FileCheck --check-prefix=ALIAS %s
// ALIAS: @__safec_link_records = {{.*}}\0AD run.no_strict_aliasing {{.*}}\0AU takes_opaque.no_strict_aliasing {{.*}}\0AE\0A"

// Off unless asked for, and the last flag wins.
// RUN: %clang -target x86_64-linux-gnu -fsafe-c -mllvm -safe-c-ownership=false -ffreestanding -nostdinc -isystem %t/sys -S -emit-llvm %t/a.c -o %t/default.ll
// RUN: %clang -target x86_64-linux-gnu -fsafe-c -fsafe-c-link-records -fno-safe-c-link-records -mllvm -safe-c-ownership=false -ffreestanding -nostdinc -isystem %t/sys -S -emit-llvm %t/a.c -o %t/off.ll
// RUN: diff %t/default.ll %t/off.ll
// RUN: FileCheck --check-prefix=DEFAULT --implicit-check-not=__safec_link_ %s < %t/default.ll
// DEFAULT: @__safec_type_differs_or_defined_without_safe_c.sized.

// Nothing shared, nothing to check.
// RUN: %clang -target x86_64-linux-gnu -fsafe-c -fsafe-c-link-records -mllvm -safe-c-ownership=false -ffreestanding -nostdinc -isystem %t/sys -S -emit-llvm %t/empty.c -o - | FileCheck --check-prefix=EMPTY %s
// EMPTY-NOT: __safec_link_

//--- sys/sys.h
struct sysinner;
struct sys { struct sysinner *p; };
int libfn(struct sys *s);

//--- a.c
#include <sys.h>
struct opaque;
struct viafn;
struct leaf { int x; };
struct inner { struct leaf *l; };
struct held { struct opaque *o; };
struct outer {
  struct outer *_Nullable next;
  struct held h;
  struct { struct inner *i; } unnamed;
  int (*fn)(struct viafn *v);
};
typedef struct { int x; } td;
enum color { RED, GREEN };

const int sized[2] = {1, 2};
extern const struct leaf var;
const struct leaf var = {0};
int takes_opaque(struct opaque *o);
int callback(int (*_Nullable fn)(struct outer *o, struct inner *i));
int takes_typedef(td *t, enum color c);
int takes_system(struct sys *s);
int takes_atomic(struct opaque *_Atomic *o);
int unused(struct outer *o);
__unsafe int vouched(struct outer *o);
__attribute__((error("assert"))) void failed(void);
int run(struct outer *o, struct opaque *op, td *t, struct sys *s, struct opaque *_Atomic *at) {
  struct outer { long y; };
  extern int takes_scoped(struct outer *o);
  struct outer mine = {0};
  if (0)
    failed();
  return takes_opaque(op) + callback(0) + takes_typedef(t, RED) +
         takes_scoped(&mine) + takes_system(s) + takes_atomic(at) + vouched(o) +
         libfn(s);
}

//--- empty.c
static int f(void) { return 1; }
