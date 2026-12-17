; With skip-debug-vars, SROA leaves alone an alloca that a debug record names
; (here the user variable %x, even unused %y) and still splits and promotes
; the temporaries.
; RUN: opt < %s -passes='sroa<skip-debug-vars>' -S | FileCheck %s
; RUN: opt < %s -passes='sroa' -S | FileCheck %s --check-prefix=ALL
; RUN: opt < %s -passes='sroa<preserve-cfg;skip-debug-vars>' -print-pipeline-passes -disable-output | FileCheck %s --check-prefix=PIPE

; CHECK-LABEL: define i64 @f(
; CHECK-NEXT: entry:
; CHECK-NEXT: %x = alloca i64
; CHECK-NEXT: %y = alloca i64
; CHECK-NOT: %tmp
; CHECK: ret i64

; ALL-LABEL: define i64 @f(
; ALL-NOT: alloca
; ALL: ret i64

; PIPE: sroa<preserve-cfg;skip-debug-vars>

define i64 @f(i64 %a, i64 %b) !dbg !5 {
entry:
  %x = alloca i64, align 8
  %y = alloca i64, align 8
  %tmp = alloca { i64, i64 }, align 8
  #dbg_declare(ptr %x, !9, !DIExpression(), !11)
  #dbg_declare(ptr %y, !12, !DIExpression(), !11)
  store i64 %a, ptr %tmp, align 8
  %hi = getelementptr inbounds i8, ptr %tmp, i64 8
  store i64 %b, ptr %hi, align 8
  %lo.v = load i64, ptr %tmp, align 8
  %hi.v = load i64, ptr %hi, align 8
  %sum = add i64 %lo.v, %hi.v
  store i64 %sum, ptr %x, align 8, !dbg !11
  %r = load i64, ptr %x, align 8, !dbg !11
  ret i64 %r, !dbg !11
}

!llvm.dbg.cu = !{!0}
!llvm.module.flags = !{!3, !4}

!0 = distinct !DICompileUnit(language: DW_LANG_C11, file: !1, producer: "clang", isOptimized: false, runtimeVersion: 0, emissionKind: FullDebug)
!1 = !DIFile(filename: "t.c", directory: "/")
!3 = !{i32 2, !"Debug Info Version", i32 3}
!4 = !{i32 7, !"Dwarf Version", i32 5}
!5 = distinct !DISubprogram(name: "f", scope: !1, file: !1, line: 1, type: !6, scopeLine: 1, spFlags: DISPFlagDefinition, unit: !0, retainedNodes: !8)
!6 = !DISubroutineType(types: !7)
!7 = !{!10, !10, !10}
!8 = !{}
!9 = !DILocalVariable(name: "x", scope: !5, file: !1, line: 2, type: !10)
!10 = !DIBasicType(name: "long", size: 64, encoding: DW_ATE_signed)
!11 = !DILocation(line: 2, column: 3, scope: !5)
!12 = !DILocalVariable(name: "y", scope: !5, file: !1, line: 3, type: !10)
