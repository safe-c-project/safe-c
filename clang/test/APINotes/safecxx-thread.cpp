// RUN: rm -rf %t && mkdir -p %t
// RUN: %clang_cc1 -fmodules -fimplicit-module-maps -fmodules-cache-path=%t/ModulesCache -fdisable-module-hash -fapinotes-modules -I %S/Inputs/Headers %s -x c++ -ast-dump -ast-dump-filter Shared | FileCheck -check-prefix=CHECK-SHARED %s
// RUN: %clang_cc1 -fmodules -fimplicit-module-maps -fmodules-cache-path=%t/ModulesCache -fdisable-module-hash -fapinotes-modules -I %S/Inputs/Headers %s -x c++ -ast-dump -ast-dump-filter Erased | FileCheck -check-prefix=CHECK-ERASED %s
// RUN: %clang_cc1 -fmodules -fimplicit-module-maps -fmodules-cache-path=%t/ModulesCache -fdisable-module-hash -fapinotes-modules -I %S/Inputs/Headers %s -x c++ -ast-dump -ast-dump-filter Plain | FileCheck -check-prefix=CHECK-PLAIN %s

#include "SafeCXXThread.h"

lib::Shared<int> s;
lib::Erased e;
lib::Plain p;

// CHECK-SHARED: SafeCXXThreadAttr {{.*}} Implicit SharedOwner
// CHECK-ERASED: SafeCXXThreadAttr {{.*}} Implicit NotSend
// CHECK-PLAIN: CXXRecordDecl {{.*}} Plain
// CHECK-PLAIN-NOT: SafeCXXThreadAttr
