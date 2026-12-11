// RUN: rm -rf %t && mkdir -p %t
// RUN: %clang_cc1 -fmodules -fimplicit-module-maps -fmodules-cache-path=%t/ModulesCache -fdisable-module-hash -fapinotes-modules -I %S/Inputs/Headers %s -x c++ -ast-dump -ast-dump-filter Vec | FileCheck -check-prefix=CHECK-VEC %s
// RUN: %clang_cc1 -fmodules -fimplicit-module-maps -fmodules-cache-path=%t/ModulesCache -fdisable-module-hash -fapinotes-modules -I %S/Inputs/Headers %s -x c++ -ast-dump -ast-dump-filter View | FileCheck -check-prefix=CHECK-VIEW %s
// RUN: %clang_cc1 -fmodules -fimplicit-module-maps -fmodules-cache-path=%t/ModulesCache -fdisable-module-hash -fapinotes-modules -I %S/Inputs/Headers %s -x c++ -ast-dump -ast-dump-filter Plain | FileCheck -check-prefix=CHECK-PLAIN %s

#include "SafeCXXKind.h"

lib::Vec<int> v;
lib::View w;
lib::Plain p;

// CHECK-VEC: OwnerAttr {{.*}} Implicit
// CHECK-VIEW: PointerAttr {{.*}} Implicit
// CHECK-PLAIN: CXXRecordDecl {{.*}} Plain
// CHECK-PLAIN-NOT: OwnerAttr
