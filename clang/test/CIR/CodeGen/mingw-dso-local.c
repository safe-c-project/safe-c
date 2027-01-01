// MinGW declarations may be auto-imported unless auto-import is disabled.
// Native TLS declarations remain DSO local.
// RUN: %clang_cc1 -triple x86_64-w64-mingw32 -fclangir -emit-llvm %s -o - | FileCheck %s --check-prefix=AUTO
// RUN: %clang_cc1 -triple x86_64-w64-mingw32 -fclangir -emit-llvm -fno-auto-import %s -o - | FileCheck %s --check-prefix=NOAUTO

extern int imported;
extern __thread int tls_imported;
int use(void) { return imported + tls_imported; }

// AUTO: @imported = external global i32
// AUTO: @tls_imported = external dso_local thread_local global i32
// NOAUTO: @imported = external dso_local global i32
// NOAUTO: @tls_imported = external dso_local thread_local global i32
