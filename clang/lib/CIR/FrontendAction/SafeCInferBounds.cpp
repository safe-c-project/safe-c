//===- SafeCInferBounds.cpp - bounds annotations inferred on CIR ----------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// The facts half of safec-migrate (clang/utils/safe-c/migrate): build CIR for
// a plain C file (not -fsafe-c: Safe C's errors on unannotated code would stop
// CIR generation) and print what each pointer parameter and pointer field
// needs. migrate.ts joins the lines of every file, solves them, edits the
// source, and has the compiler confirm each edit.
//
// An element access p[e] is "bounded by" b when a guard proves e < b on every
// path to it: a loop condition, an if or else branch, the left side of &&, or
// an earlier 'if (...) return/break/continue', with nothing in between storing
// to what the guard read. Indexes and bounds are compared as base + constant,
// so 'i + 1 < n' bounds p[i] and p[i + 1] by n. A bound is a constant, an
// integer parameter never assigned, or (for a field) a field of the same
// object. A constant index c is bounded by the constant c + 1.
//
//   safec-param: <fn> <i> <file>:<line>:<col> <name> <names>
//       where to write parameter i's annotation (each declaration), and that
//       declaration's parameter names, comma separated ('_' for none);
//   safec-need: <fn> <i> <n> exact|bound
//       every access to parameter i is below the constant n; 'exact' when
//       some access is at index n - 1 itself, 'bound' when n comes from a
//       guard and may be above what is reached;
//   safec-needp: <fn> <i> <k>
//       every access to parameter i is below parameter k;
//   safec-call: <caller> <callee> <file>:<line> <arg>...
//       one direct call, one token per argument: P<k> the caller's pointer
//       parameter k, p<k> its integer parameter k never assigned, a<n> an array of n
//       elements, l a local pointer (it carries its own bounds under
//       -fsafe-c), c<n> an integer constant, o any other pointer, i any other
//       integer, - anything else;
//   safec-defined: <fn>
//       the function's body is in this file; a parameter passed to one that
//       is not defined in the project (memcpy) is left alone, as nothing
//       says how much the callee reads;
//   safec-address-taken: <fn>
//       the function is used as a pointer, so its type must not change;
//   safec-field: <record> <field> <file>:<line>:<col>
//       where to write a pointer field's annotation;
//   safec-fint: <record> <field>
//       an integer field, which can count another;
//   safec-fuse: <record> <field> bad | <bound>...
//       one access to the field's elements and what bounds it: c<n>, or f<g>
//       for field g of the same object; 'bad' for any other use of the
//       pointer (passed on, copied), which could read past the count.
//
// <fn> is the function's name, or <file>#<name> for a static one. A wrong
// count never makes an access unchecked: under -fsafe-c every call is checked
// against it and every access traps past it.
//
//===----------------------------------------------------------------------===//

#include "clang/CIR/FrontendAction/SafeCInferBounds.h"
#include "clang/AST/ASTConsumer.h"
#include "clang/AST/ASTContext.h"
#include "clang/AST/Decl.h"
#include "clang/AST/RecursiveASTVisitor.h"
#include "clang/Basic/SourceManager.h"
#include "clang/CIR/CIRGenerator.h"
#include "clang/CIR/Dialect/IR/CIRDialect.h"
#include "clang/CIR/Interfaces/CIRLoopOpInterface.h"
#include "clang/Frontend/CompilerInstance.h"
#include "clang/Frontend/FrontendAction.h"
#include "clang/Frontend/MultiplexConsumer.h"
#include "llvm/ADT/DenseMap.h"
#include "llvm/ADT/SmallPtrSet.h"
#include "llvm/ADT/StringMap.h"
#include "llvm/ADT/StringSet.h"
#include "llvm/Support/raw_ostream.h"
#include <functional>
#include <optional>
#include <set>

using namespace clang;

namespace {

unsigned intWidth(mlir::Type T) {
  if (auto I = mlir::dyn_cast<cir::IntType>(T))
    return I.getWidth();
  return 0;
}

/// Through integral casts that keep every value (widening, or to the same
/// width and signedness); a narrowing cast could make a guard prove nothing.
mlir::Value strip(mlir::Value V) {
  for (unsigned K = 0; K < 8; ++K) {
    auto C = V.getDefiningOp<cir::CastOp>();
    if (!C || C.getKind() != cir::CastKind::integral)
      return V;
    auto From = mlir::dyn_cast<cir::IntType>(C.getSrc().getType());
    auto To = mlir::dyn_cast<cir::IntType>(C.getType());
    if (!From || !To || To.getWidth() < From.getWidth() ||
        (To.getWidth() == From.getWidth() && To.isSigned() != From.isSigned()))
      return V;
    V = C.getSrc();
  }
  return V;
}

std::optional<int64_t> constantOf(mlir::Value V) {
  V = strip(V);
  if (auto C = V.getDefiningOp<cir::ConstantOp>())
    if (auto I = mlir::dyn_cast<cir::IntAttr>(C.getValue()))
      return I.getSInt();
  return std::nullopt;
}

/// An integer as Base + Off; a null Base is the constant Off.
struct Affine {
  mlir::Value Base;
  int64_t Off = 0;
};

Affine affine(mlir::Value V) {
  Affine A;
  for (unsigned K = 0; K < 8; ++K) {
    V = strip(V);
    if (std::optional<int64_t> C = constantOf(V)) {
      A.Off += *C;
      return A;
    }
    mlir::Operation *Op = V.getDefiningOp();
    if (!Op)
      break;
    StringRef N = Op->getName().getStringRef();
    if ((N == "cir.inc" || N == "cir.dec") && Op->getNumOperands() == 1) {
      A.Off += N == "cir.inc" ? 1 : -1;
      V = Op->getOperand(0);
      continue;
    }
    if ((N == "cir.add" || N == "cir.sub") && Op->getNumOperands() == 2) {
      if (std::optional<int64_t> C = constantOf(Op->getOperand(1))) {
        A.Off += N == "cir.add" ? *C : -*C;
        V = Op->getOperand(0);
        continue;
      }
      if (std::optional<int64_t> C = constantOf(Op->getOperand(0));
          C && N == "cir.add") {
        A.Off += *C;
        V = Op->getOperand(1);
        continue;
      }
    }
    break;
  }
  A.Base = V;
  return A;
}

bool sameValue(mlir::Value A, mlir::Value B);

/// The same place: one local slot, or one field of the same object.
bool samePlace(mlir::Value A, mlir::Value B) {
  if (A == B)
    return A.getDefiningOp<cir::AllocaOp>() != nullptr;
  auto MA = A.getDefiningOp<cir::GetMemberOp>();
  auto MB = B.getDefiningOp<cir::GetMemberOp>();
  return MA && MB && MA.getIndex() == MB.getIndex() &&
         MA.getAddr().getType() == MB.getAddr().getType() &&
         sameValue(MA.getAddr(), MB.getAddr());
}

/// Two values the same at the point both are read, provided nothing stores
/// to what they load in between (checked by the caller).
bool sameValue(mlir::Value A, mlir::Value B) {
  A = strip(A);
  B = strip(B);
  if (A == B)
    return true;
  if (!A || !B)
    return false;
  std::optional<int64_t> CA = constantOf(A), CB = constantOf(B);
  if (CA || CB)
    return CA && CB && *CA == *CB;
  auto LA = A.getDefiningOp<cir::LoadOp>();
  auto LB = B.getDefiningOp<cir::LoadOp>();
  if (LA || LB)
    return LA && LB && samePlace(LA.getAddr(), LB.getAddr());
  mlir::Operation *OA = A.getDefiningOp(), *OB = B.getDefiningOp();
  if (!OA || !OB || OA->getName() != OB->getName() ||
      OA->getNumOperands() != OB->getNumOperands())
    return false;
  StringRef N = OA->getName().getStringRef();
  if (N != "cir.add" && N != "cir.sub" && N != "cir.mul" && N != "cir.inc" &&
      N != "cir.dec")
    return false;
  for (unsigned I = 0; I < OA->getNumOperands(); ++I)
    if (!sameValue(OA->getOperand(I), OB->getOperand(I)))
      return false;
  return true;
}

bool sameBase(mlir::Value A, mlir::Value B) {
  if (!A || !B)
    return !A && !B;
  return sameValue(A, B);
}

/// X < U, both as base + constant.
struct Fact {
  Affine X, U;
};

/// What condition \p C being \p Pos says, as strict < facts.
void factsOf(mlir::Value C, bool Pos, SmallVectorImpl<Fact> &Out,
             unsigned Depth = 0) {
  if (Depth > 6 || !C)
    return;
  // In C a comparison is an int: bool_to_int, then int_to_bool to test it.
  if (auto Cast = C.getDefiningOp<cir::CastOp>();
      Cast && (Cast.getKind() == cir::CastKind::int_to_bool ||
               Cast.getKind() == cir::CastKind::bool_to_int))
    return factsOf(Cast.getSrc(), Pos, Out, Depth + 1);
  if (auto Cmp = C.getDefiningOp<cir::CmpOp>()) {
    cir::CmpOpKind K = Cmp.getKind();
    if (!Pos) {
      switch (K) {
      case cir::CmpOpKind::lt: K = cir::CmpOpKind::ge; break;
      case cir::CmpOpKind::le: K = cir::CmpOpKind::gt; break;
      case cir::CmpOpKind::gt: K = cir::CmpOpKind::le; break;
      case cir::CmpOpKind::ge: K = cir::CmpOpKind::lt; break;
      default: return;
      }
    }
    if (!intWidth(Cmp.getLhs().getType()))
      return;
    Affine L = affine(Cmp.getLhs()), R = affine(Cmp.getRhs());
    switch (K) {
    case cir::CmpOpKind::lt: Out.push_back({L, R}); break;
    case cir::CmpOpKind::gt: Out.push_back({R, L}); break;
    case cir::CmpOpKind::le: R.Off += 1; Out.push_back({L, R}); break;
    case cir::CmpOpKind::ge: L.Off += 1; Out.push_back({R, L}); break;
    default: break;
    }
    return;
  }
  if (auto Not = C.getDefiningOp<cir::NotOp>())
    return factsOf(Not.getInput(), !Pos, Out, Depth + 1);
  // 'a && b' is a ternary yielding b or false; 'a || b' yields true or b.
  if (auto T = C.getDefiningOp<cir::TernaryOp>()) {
    auto Yielded = [](mlir::Region &R) -> mlir::Value {
      if (R.empty())
        return {};
      if (auto Y = mlir::dyn_cast<cir::YieldOp>(R.back().getTerminator()))
        if (Y.getNumOperands() == 1)
          return Y.getOperand(0);
      return {};
    };
    auto IsBool = [](mlir::Value V, bool B) {
      if (auto K = V ? V.getDefiningOp<cir::ConstantOp>() : nullptr)
        if (auto A = mlir::dyn_cast<cir::BoolAttr>(K.getValue()))
          return A.getValue() == B;
      return false;
    };
    mlir::Value TV = Yielded(T.getTrueRegion()), FV = Yielded(T.getFalseRegion());
    if (Pos && IsBool(FV, false)) {
      factsOf(T.getCond(), true, Out, Depth + 1);
      factsOf(TV, true, Out, Depth + 1);
    } else if (!Pos && IsBool(TV, true)) {
      factsOf(T.getCond(), false, Out, Depth + 1);
      factsOf(FV, false, Out, Depth + 1);
    }
  }
}

/// The places a value reads, for checking nothing stores to them.
void readsOf(mlir::Value V, SmallVectorImpl<mlir::Value> &Places,
             bool &Fields, unsigned Depth = 0) {
  V = V ? strip(V) : V;
  if (!V || Depth > 8)
    return;
  if (auto L = V.getDefiningOp<cir::LoadOp>()) {
    mlir::Value A = L.getAddr();
    Places.push_back(A);
    if (auto M = A.getDefiningOp<cir::GetMemberOp>()) {
      Fields = true;
      readsOf(M.getAddr(), Places, Fields, Depth + 1);
    }
    return;
  }
  if (mlir::Operation *Op = V.getDefiningOp())
    for (mlir::Value O : Op->getOperands())
      readsOf(O, Places, Fields, Depth + 1);
}

/// A slot whose address goes nowhere but its own loads and stores.
bool privateSlot(cir::AllocaOp A) {
  for (mlir::Operation *U : A->getUsers()) {
    if (auto L = mlir::dyn_cast<cir::LoadOp>(U); L && L.getAddr() == A)
      continue;
    if (auto S = mlir::dyn_cast<cir::StoreOp>(U); S && S.getAddr() == A)
      continue;
    return false;
  }
  return true;
}

bool isLoop(mlir::Operation *Op) { return mlir::isa<cir::LoopOpInterface>(Op); }

/// May \p S run after the guard and before \p A? Both are inside the guarded
/// stretch; S before A in program order, or after it inside a loop that also
/// holds A (the next turn sees S), counts.
bool mayRunBetween(mlir::Operation *S, mlir::Operation *A,
                   mlir::Operation *Limit) {
  for (mlir::Operation *X = S; X; X = X->getParentOp()) {
    mlir::Block *B = X->getBlock();
    if (!B)
      return true;
    mlir::Operation *AA = B->findAncestorOpInBlock(*A);
    if (!AA)
      continue;
    if (AA == X)
      return true; // different regions of one op (if/else, loop parts)
    if (X->isBeforeInBlock(AA))
      return true;
    for (mlir::Operation *L = A->getParentOp(); L && L != Limit;
         L = L->getParentOp())
      if (isLoop(L) && L->isAncestor(S))
        return true;
    return false;
  }
  return true;
}

/// One guard: facts that hold for ops in \p Region (all of it), or for ops
/// after \p After in its block.
struct Guard {
  SmallVector<Fact, 2> Facts;
  mlir::Region *Region = nullptr;
  mlir::Operation *After = nullptr;
};

/// Does this op always leave the stretch that follows it: a then-region
/// ending in return, break or continue?
bool alwaysExits(mlir::Region &R) {
  if (R.empty())
    return false;
  for (mlir::Operation &Op : R.back())
    if (mlir::isa<cir::ReturnOp, cir::BreakOp, cir::ContinueOp>(Op))
      return true;
  return false;
}

/// Guards over \p A, innermost first.
void guardsOver(mlir::Operation *A, mlir::Operation *Fn,
                SmallVectorImpl<Guard> &Out) {
  for (mlir::Operation *Child = A; Child && Child != Fn;
       Child = Child->getParentOp()) {
    mlir::Operation *P = Child->getParentOp();
    if (!P)
      break;
    mlir::Region *R = Child->getParentRegion();
    // Earlier 'if (bad) return;' in the same block, possibly in a scope.
    for (mlir::Operation *Prev = Child->getPrevNode(); Prev;
         Prev = Prev->getPrevNode()) {
      auto Check = [&](mlir::Operation *Op) {
        auto If = mlir::dyn_cast<cir::IfOp>(Op);
        if (!If || !If.getElseRegion().empty() ||
            !alwaysExits(If.getThenRegion()))
          return;
        Guard G;
        factsOf(If.getCondition(), false, G.Facts);
        G.After = Prev;
        if (!G.Facts.empty())
          Out.push_back(G);
      };
      Check(Prev);
      if (auto S = mlir::dyn_cast<cir::ScopeOp>(Prev))
        if (!S.getScopeRegion().empty())
          for (mlir::Operation &In : S.getScopeRegion().front())
            Check(&In);
    }
    Guard G;
    G.Region = R;
    if (auto L = mlir::dyn_cast<cir::LoopOpInterface>(P)) {
      if (R == &L.getBody() && !mlir::isa<cir::DoWhileOp>(P))
        if (auto Cond = mlir::dyn_cast<cir::ConditionOp>(
                L.getCond().back().getTerminator()))
          factsOf(Cond.getCondition(), true, G.Facts);
    } else if (auto If = mlir::dyn_cast<cir::IfOp>(P)) {
      factsOf(If.getCondition(), R == &If.getThenRegion(), G.Facts);
    } else if (auto T = mlir::dyn_cast<cir::TernaryOp>(P)) {
      factsOf(T.getCond(), R == &T.getTrueRegion(), G.Facts);
    }
    if (!G.Facts.empty())
      Out.push_back(G);
  }
}

/// Nothing in the guard's stretch, before \p A, stores to a place \p V
/// reads (or, for a field, calls out with a pointer or stores through one).
bool stillHolds(const Guard &G, mlir::Operation *A, mlir::Value V) {
  SmallVector<mlir::Value, 4> Places;
  bool Fields = false;
  readsOf(V, Places, Fields);
  for (mlir::Value P : Places)
    if (auto S = P.getDefiningOp<cir::AllocaOp>(); S && !privateSlot(S))
      return false;
  mlir::Operation *Limit =
      G.Region ? G.Region->getParentOp() : G.After->getParentOp();
  bool Ok = true;
  auto Visit = [&](mlir::Operation *Op) {
    if (!Ok || Op == A || !mayRunBetween(Op, A, Limit))
      return;
    if (auto St = mlir::dyn_cast<cir::StoreOp>(Op)) {
      mlir::Value To = St.getAddr();
      for (mlir::Value P : Places)
        if (samePlace(P, To) || P == To) {
          Ok = false;
          return;
        }
      if (auto M = To.getDefiningOp<cir::GetMemberOp>()) {
        for (mlir::Value P : Places)
          if (auto PM = P.getDefiningOp<cir::GetMemberOp>();
              PM && PM.getIndex() == M.getIndex() &&
              PM.getAddr().getType() == M.getAddr().getType())
            Ok = false; // the same field, maybe of another object
        return;
      }
      if (Fields && !To.getDefiningOp<cir::AllocaOp>() &&
          !To.getDefiningOp<cir::PtrStrideOp>())
        Ok = false; // through a pointer that may be the field
      return;
    }
    if (Fields && mlir::isa<cir::CallOp>(Op))
      for (mlir::Value O : Op->getOperands())
        if (mlir::isa<cir::PointerType>(O.getType()))
          Ok = false;
  };
  if (G.Region) {
    G.Region->walk([&](mlir::Operation *Op) { Visit(Op); });
  } else {
    for (mlir::Operation *Op = G.After->getNextNode(); Op && Ok;
         Op = Op->getNextNode())
      Op->walk([&](mlir::Operation *In) { Visit(In); });
  }
  return Ok;
}

/// What bounds one access: the least constant, and the values it is below.
struct Bounds {
  std::optional<int64_t> Const;
  /// Const is the index itself (p[3]), not a guard's limit, which may be
  /// above any index actually reached ('i < 16; i += 4' with p[i + 3]).
  bool Exact = false;
  SmallVector<mlir::Value, 2> Values;
};

/// Bounds of the access \p A (a load or store) at index \p Idx.
Bounds boundsOf(mlir::Operation *A, mlir::Value Idx, mlir::Operation *Fn) {
  Bounds B;
  Affine I = affine(Idx);
  if (!I.Base) {
    if (I.Off < 0)
      return B;
    B.Const = I.Off + 1;
    B.Exact = true;
  }
  SmallVector<Guard, 4> Guards;
  guardsOver(A, Fn, Guards);
  for (const Guard &G : Guards)
    for (const Fact &F : G.Facts) {
      if (!sameBase(I.Base, F.X.Base))
        continue;
      if (I.Base && !stillHolds(G, A, I.Base))
        continue;
      if (!F.U.Base) {
        // I.Base + F.X.Off < F.U.Off, so the index < F.U.Off - F.X.Off + I.Off.
        int64_t N = F.U.Off - F.X.Off + I.Off;
        if (N > 0 && (!B.Const || N < *B.Const)) {
          B.Const = N;
          B.Exact = false;
        }
        continue;
      }
      if (I.Off > F.X.Off - F.U.Off || !stillHolds(G, A, F.U.Base))
        continue;
      B.Values.push_back(F.U.Base);
    }
  return B;
}

/// Element accesses of pointer \p P: (access, index), with a constant 0 index
/// for '*p'. False if P is used any other way that could read past a count
/// (passed on, copied, offset and kept) unless \p Calls collects calls.
bool accessesOf(mlir::Value P,
                SmallVectorImpl<std::pair<mlir::Operation *, mlir::Value>> &Out,
                SmallVectorImpl<cir::CallOp> *Calls) {
  SmallVector<mlir::Value, 4> Ps{P};
  for (unsigned K = 0; K < Ps.size(); ++K)
    for (mlir::Operation *U : Ps[K].getUsers()) {
      if (auto C = mlir::dyn_cast<cir::CastOp>(U);
          C && C.getKind() == cir::CastKind::bitcast) {
        Ps.push_back(C.getResult());
        continue;
      }
      if (auto PS = mlir::dyn_cast<cir::PtrStrideOp>(U)) {
        if (PS.getBase() != Ps[K])
          return false;
        // Only an element read or written here: 'p + 1' passed on (to
        // memcpy, say) may be read far past index 1.
        for (mlir::Operation *SU : PS.getResult().getUsers()) {
          auto SL = mlir::dyn_cast<cir::LoadOp>(SU);
          auto SS = mlir::dyn_cast<cir::StoreOp>(SU);
          if (SL && SL.getAddr() == PS.getResult())
            Out.push_back({SL, PS.getStride()});
          else if (SS && SS.getAddr() == PS.getResult())
            Out.push_back({SS, PS.getStride()});
          else
            return false;
        }
        continue;
      }
      if (auto L = mlir::dyn_cast<cir::LoadOp>(U); L && L.getAddr() == Ps[K]) {
        Out.push_back({L, {}});
        continue;
      }
      if (auto S = mlir::dyn_cast<cir::StoreOp>(U); S && S.getAddr() == Ps[K]) {
        Out.push_back({S, {}});
        continue;
      }
      if (auto Call = mlir::dyn_cast<cir::CallOp>(U)) {
        if (!Calls || Call.isIndirect() || !Call.getCallee())
          return false;
        Calls->push_back(Call);
        continue;
      }
      if (mlir::isa<cir::CmpOp>(U))
        continue;
      if (auto C = mlir::dyn_cast<cir::CastOp>(U);
          C && C.getKind() == cir::CastKind::ptr_to_bool)
        continue;
      if (!Calls)
        return false; // a field's pointer copied or returned
      // A parameter returned or copied keeps working: a copy takes the
      // parameter's bounds under -fsafe-c.
    }
  return true;
}

/// Functions named other than as a call's callee: their address is taken.
struct FunctionRefs : RecursiveASTVisitor<FunctionRefs> {
  llvm::SmallPtrSet<const DeclRefExpr *, 32> Called;
  llvm::StringSet<> Taken;
  bool VisitCallExpr(CallExpr *C) {
    if (auto *R = dyn_cast<DeclRefExpr>(C->getCallee()->IgnoreParenImpCasts()))
      Called.insert(R);
    return true;
  }
  bool VisitDeclRefExpr(DeclRefExpr *R) {
    if (isa<FunctionDecl>(R->getDecl()) && !Called.contains(R))
      Taken.insert(R->getDecl()->getName());
    return true;
  }
};

struct Records : RecursiveASTVisitor<Records> {
  SmallVector<const RecordDecl *, 16> Defs;
  bool VisitRecordDecl(RecordDecl *R) {
    if (R->isThisDeclarationADefinition() && R->isStruct() &&
        !R->getName().empty())
      Defs.push_back(R);
    return true;
  }
};

class Consumer : public ASTConsumer {
  CompilerInstance &CI;
  SmallVector<DeclGroupRef, 64> Groups;
  llvm::StringMap<const FunctionDecl *> ByName;

public:
  explicit Consumer(CompilerInstance &CI) : CI(CI) {}
  bool HandleTopLevelDecl(DeclGroupRef D) override {
    Groups.push_back(D);
    return true;
  }
  void HandleTranslationUnit(ASTContext &Ctx) override;

private:
  /// A function's name across files: a static one is known only in its file.
  std::string key(StringRef Name) {
    const FunctionDecl *FD = ByName.lookup(Name);
    if (!FD || FD->isExternallyVisible())
      return Name.str();
    PresumedLoc PL = CI.getSourceManager().getPresumedLoc(
        FD->getDefinition() ? FD->getDefinition()->getLocation()
                            : FD->getLocation());
    return (Twine(PL.isValid() ? PL.getFilename() : "?") + "#" + Name).str();
  }
  bool writableAt(SourceLocation L) {
    SourceManager &SM = CI.getSourceManager();
    return L.isValid() && !L.isMacroID() && !SM.isInSystemHeader(L);
  }
  std::string where(SourceLocation L) {
    PresumedLoc PL = CI.getSourceManager().getPresumedLoc(L);
    return (Twine(PL.getFilename()) + ":" + Twine(PL.getLine()) + ":" +
            Twine(PL.getColumn()))
        .str();
  }
  void places(const FunctionDecl *FD, StringRef Key, unsigned Param);
  void calls(cir::FuncOp F, StringRef Key,
             const llvm::DenseMap<mlir::Operation *, unsigned> &ParamSlot,
             const llvm::SmallDenseSet<unsigned, 8> &Fixed);
  void fields(cir::FuncOp F);
  void records(ASTContext &Ctx);
};

std::string locOf(mlir::Location Loc) {
  if (auto Fu = mlir::dyn_cast<mlir::FusedLoc>(Loc);
      Fu && !Fu.getLocations().empty())
    Loc = Fu.getLocations().front();
  if (auto FL = mlir::dyn_cast<mlir::FileLineColLoc>(Loc))
    return (Twine(FL.getFilename().getValue()) + ":" + Twine(FL.getLine()))
        .str();
  return "?";
}

void Consumer::calls(cir::FuncOp F, StringRef Key,
                     const llvm::DenseMap<mlir::Operation *, unsigned> &ParamSlot,
                     const llvm::SmallDenseSet<unsigned, 8> &Fixed) {
  // A local pointer has the bounds of what is stored into it. It can meet a
  // count only if every value stored is an array (or a place in one) or a
  // fresh allocation; one copied from an unannotated parameter or returned
  // by a call has the bounds of a single element.
  std::function<bool(mlir::Value, unsigned)> Bounded = [&](mlir::Value V,
                                                           unsigned Depth) {
    if (Depth > 3)
      return false;
    if (auto C = V.getDefiningOp<cir::CastOp>()) {
      if (C.getKind() == cir::CastKind::array_to_ptrdecay)
        return true;
      if (C.getKind() == cir::CastKind::bitcast)
        return Bounded(C.getSrc(), Depth + 1);
      return false;
    }
    if (auto PS = V.getDefiningOp<cir::PtrStrideOp>())
      return Bounded(PS.getBase(), Depth + 1);
    if (auto Call = V.getDefiningOp<cir::CallOp>())
      return Call.getCallee() &&
             llvm::is_contained({"malloc", "calloc", "realloc"},
                                Call.getCallee()->str());
    if (auto L = V.getDefiningOp<cir::LoadOp>()) {
      auto A = L.getAddr().getDefiningOp<cir::AllocaOp>();
      if (!A || ParamSlot.count(A))
        return false;
      if (mlir::isa<cir::ArrayType>(A.getAllocaType()))
        return true;
      for (mlir::Operation *U : A->getUsers())
        if (auto St = mlir::dyn_cast<cir::StoreOp>(U);
            St && St.getAddr() == A.getResult() &&
            !Bounded(St.getValue(), Depth + 1))
          return false;
      return true;
    }
    return false;
  };
  auto ParamOf = [&](mlir::Value V) -> std::optional<unsigned> {
    if (auto L = strip(V).getDefiningOp<cir::LoadOp>())
      if (auto It = ParamSlot.find(L.getAddr().getDefiningOp());
          It != ParamSlot.end())
        return It->second;
    return std::nullopt;
  };
  F.walk([&](cir::CallOp Call) {
    if (Call.isIndirect() || !Call.getCallee() ||
        !ByName.count(*Call.getCallee()))
      return;
    std::string Line = "safec-call: " + Key.str() + " " +
                       key(*Call.getCallee()) + " " + locOf(Call.getLoc());
    for (mlir::Value Op : Call.getArgOperands()) {
      std::string T = "-";
      mlir::Value V = Op;
      while (auto C = V.getDefiningOp<cir::CastOp>()) {
        if (C.getKind() != cir::CastKind::bitcast)
          break;
        V = C.getSrc();
      }
      if (mlir::isa<cir::PointerType>(V.getType())) {
        T = "o";
        if (std::optional<unsigned> K = ParamOf(V))
          T = "P" + std::to_string(*K);
        else if (auto C = V.getDefiningOp<cir::CastOp>();
                 C && C.getKind() == cir::CastKind::array_to_ptrdecay) {
          if (auto P = mlir::dyn_cast<cir::PointerType>(C.getSrc().getType()))
            if (auto AT = mlir::dyn_cast<cir::ArrayType>(P.getPointee()))
              T = "a" + std::to_string(AT.getSize());
        } else if (Bounded(V, 0)) {
          T = "l";
        }
      } else if (intWidth(Op.getType())) {
        T = "i";
        if (std::optional<int64_t> C = constantOf(Op))
          T = "c" + std::to_string(*C);
        else if (std::optional<unsigned> K = ParamOf(Op); K && Fixed.count(*K))
          T = "p" + std::to_string(*K);
      }
      Line += " " + T;
    }
    llvm::outs() << Line << "\n";
  });
}

void Consumer::places(const FunctionDecl *FD, StringRef Key, unsigned Param) {
  // Every declaration gets the same annotation: under -fsafe-c they must
  // agree.
  for (const FunctionDecl *D : FD->redecls()) {
    if (Param >= D->getNumParams())
      continue;
    const ParmVarDecl *P = D->getParamDecl(Param);
    if (!writableAt(P->getLocation()) || P->getName().empty())
      continue;
    std::string Names;
    for (const ParmVarDecl *Q : D->parameters())
      Names += (Names.empty() ? "" : ",") +
               (Q->getName().empty() ? std::string("_") : Q->getName().str());
    llvm::outs() << "safec-param: " << Key << " " << Param << " "
                 << where(P->getLocation()) << " " << P->getName() << " "
                 << Names << "\n";
  }
}

void Consumer::records(ASTContext &Ctx) {
  Records R;
  R.TraverseDecl(Ctx.getTranslationUnitDecl());
  for (const RecordDecl *RD : R.Defs) {
    if (!writableAt(RD->getLocation()))
      continue;
    for (const FieldDecl *F : RD->fields()) {
      QualType T = F->getType();
      if (T->isIntegerType() && !F->isBitField())
        llvm::outs() << "safec-fint: " << RD->getName() << " " << F->getName()
                     << "\n";
      if (T->isPointerType() && !T->isBoundsAttributedType() &&
          !T->getPointeeType()->isVoidType() &&
          !T->getPointeeType()->isFunctionType() &&
          writableAt(F->getLocation()) && !F->getName().empty())
        llvm::outs() << "safec-field: " << RD->getName() << " "
                     << F->getName() << " " << where(F->getLocation()) << "\n";
    }
  }
}

void Consumer::fields(cir::FuncOp F) {
  // The field's own address taken ('&b->p' to a free function, say): what
  // receives it may store any pointer there, with no count to match.
  F.walk([&](cir::GetMemberOp M) {
    auto PT = mlir::dyn_cast<cir::PointerType>(M.getAddr().getType());
    auto RT = PT ? mlir::dyn_cast<cir::RecordType>(PT.getPointee()) : nullptr;
    auto FT = mlir::dyn_cast<cir::PointerType>(M.getType());
    if (!RT || !RT.getName() || !FT ||
        !mlir::isa<cir::PointerType>(FT.getPointee()))
      return;
    for (mlir::Operation *U : M.getResult().getUsers()) {
      if (auto L = mlir::dyn_cast<cir::LoadOp>(U); L && L.getAddr() == M)
        continue;
      if (auto S = mlir::dyn_cast<cir::StoreOp>(U); S && S.getAddr() == M)
        continue;
      llvm::outs() << "safec-fuse: " << RT.getName().getValue() << " "
                   << M.getName() << " bad\n";
      return;
    }
  });
  F.walk([&](cir::LoadOp L) {
    auto M = L.getAddr().getDefiningOp<cir::GetMemberOp>();
    if (!M || !mlir::isa<cir::PointerType>(L.getType()))
      return;
    auto PT = mlir::dyn_cast<cir::PointerType>(M.getAddr().getType());
    auto RT = PT ? mlir::dyn_cast<cir::RecordType>(PT.getPointee()) : nullptr;
    if (!RT || !RT.getName())
      return;
    std::string Head = ("safec-fuse: " + RT.getName().getValue() + " " +
                        M.getName())
                           .str();
    SmallVector<std::pair<mlir::Operation *, mlir::Value>, 4> Acc;
    if (!accessesOf(L.getResult(), Acc, nullptr)) {
      llvm::outs() << Head << " bad\n";
      return;
    }
    for (auto [A, Idx] : Acc) {
      Bounds B;
      if (!Idx)
        B.Const = 1;
      else
        B = boundsOf(A, Idx, F);
      std::string Line = Head;
      if (B.Const)
        Line += " c" + std::to_string(*B.Const);
      for (mlir::Value V : B.Values) {
        // A field of the same object: load(get_member(<same base>, g)).
        auto VL = strip(V).getDefiningOp<cir::LoadOp>();
        auto VM = VL ? VL.getAddr().getDefiningOp<cir::GetMemberOp>() : nullptr;
        if (VM && VM.getAddr().getType() == M.getAddr().getType() &&
            sameValue(VM.getAddr(), M.getAddr()))
          Line += " f" + VM.getName().str();
      }
      if (Line == Head)
        Line += " bad";
      llvm::outs() << Line << "\n";
    }
  });
}

void Consumer::HandleTranslationUnit(ASTContext &Ctx) {
  DiagnosticsEngine &Diags = CI.getDiagnostics();
  if (Diags.hasErrorOccurred())
    return;
  llvm::StringMap<const FunctionDecl *> Defs;
  for (DeclGroupRef G : Groups)
    for (Decl *D : G)
      if (auto *FD = dyn_cast<FunctionDecl>(D)) {
        ByName[FD->getName()] = FD;
        if (FD->doesThisDeclarationHaveABody() &&
            !CI.getSourceManager().isInSystemHeader(FD->getLocation()))
          Defs[FD->getName()] = FD;
      }

  CodeGenOptions Opts = CI.getCodeGenOpts();
  Opts.OptimizationLevel = 0;
  Opts.DisableLifetimeMarkers = true;
  cir::CIRGenerator Gen(Diags, &CI.getVirtualFileSystem(), Opts);
  Gen.Initialize(Ctx);
  for (DeclGroupRef G : Groups)
    Gen.HandleTopLevelDecl(G);
  Gen.HandleTranslationUnit(Ctx);
  if (Diags.hasErrorOccurred() || !Gen.getModule())
    return;

  // A function whose address is taken (stored in a table of function
  // pointers, passed as a callback) keeps its type. Read from the AST: in CIR
  // a global initializer holds such an address as a constant, not an op.
  FunctionRefs RefsV;
  // Calls are visited before their callee expressions (pre-order).
  RefsV.TraverseDecl(Ctx.getTranslationUnitDecl());
  for (const auto &E : RefsV.Taken)
    llvm::outs() << "safec-address-taken: " << key(E.getKey()) << "\n";
  records(Ctx);

  Gen.getModule().walk([&](cir::FuncOp F) {
    if (F.isDeclaration())
      return;
    const FunctionDecl *FD = Defs.lookup(F.getSymName());
    if (!FD)
      return;
    std::string Key = key(FD->getName());
    llvm::outs() << "safec-defined: " << Key << "\n";
    fields(F);

    // Each parameter's slot, and the integer ones never assigned after.
    mlir::Block &Entry = F.getBody().front();
    llvm::DenseMap<mlir::Operation *, unsigned> ParamSlot;
    llvm::SmallDenseSet<unsigned, 8> Fixed;
    SmallVector<cir::AllocaOp, 8> Slots(Entry.getNumArguments());
    for (unsigned I = 0; I < Entry.getNumArguments(); ++I) {
      for (mlir::Operation *U : Entry.getArgument(I).getUsers())
        if (auto St = mlir::dyn_cast<cir::StoreOp>(U))
          if (auto A = St.getAddr().getDefiningOp<cir::AllocaOp>()) {
            ParamSlot[A] = I;
            Slots[I] = A;
          }
      if (!Slots[I] || !privateSlot(Slots[I]))
        continue;
      unsigned Stores = 0;
      for (mlir::Operation *U : Slots[I]->getUsers())
        Stores += mlir::isa<cir::StoreOp>(U);
      if (Stores == 1 && intWidth(Entry.getArgument(I).getType()))
        Fixed.insert(I);
    }
    calls(F, Key, ParamSlot, Fixed);

    for (unsigned I = 0; I < Entry.getNumArguments() && I < FD->getNumParams();
         ++I) {
      mlir::BlockArgument Arg = Entry.getArgument(I);
      QualType T = FD->getParamDecl(I)->getType();
      if (!mlir::isa<cir::PointerType>(Arg.getType()) || !T->isPointerType() ||
          T->isBoundsAttributedType() || T->getPointeeType()->isVoidType() ||
          T->getPointeeType()->isFunctionType())
        continue;
      // Written as an array ('U32 x[16]'): it has its size already, and
      // __counted_by on it is an error.
      if (llvm::any_of(FD->redecls(), [&](const FunctionDecl *D) {
            return I < D->getNumParams() &&
                   D->getParamDecl(I)->getOriginalType()->isArrayType();
          }))
        continue;
      // Never reassigned, address never taken.
      cir::AllocaOp Slot = Slots[I];
      if (!Slot || !privateSlot(Slot))
        continue;
      bool Reassigned = false;
      SmallVector<std::pair<mlir::Operation *, mlir::Value>, 8> Acc;
      SmallVector<cir::CallOp, 4> Calls;
      bool Ok = true;
      for (mlir::Operation *U : Slot->getUsers()) {
        if (auto St = mlir::dyn_cast<cir::StoreOp>(U)) {
          Reassigned |= St.getValue() != Arg;
          continue;
        }
        Ok &= accessesOf(mlir::cast<cir::LoadOp>(U).getResult(), Acc, &Calls);
      }
      if (Reassigned || !Ok)
        continue;
      // Every access must be bounded; the count is a bound all share.
      std::optional<int64_t> Const = 0;
      bool Exact = true;
      std::optional<std::set<unsigned>> Common;
      for (auto [A, Idx] : Acc) {
        Bounds B;
        if (!Idx)
          B.Const = 1;
        else
          B = boundsOf(A, Idx, F);
        if (B.Const && Const) {
          if (*B.Const > *Const)
            Exact = B.Exact;
          else if (*B.Const == *Const)
            Exact &= B.Exact;
          Const = std::max(*Const, *B.Const);
        } else {
          Const.reset();
        }
        std::set<unsigned> Ks;
        for (mlir::Value V : B.Values)
          if (auto L = strip(V).getDefiningOp<cir::LoadOp>())
            if (auto It = ParamSlot.find(L.getAddr().getDefiningOp());
                It != ParamSlot.end() && Fixed.count(It->second))
              Ks.insert(It->second);
        if (!Common) {
          Common = Ks;
        } else {
          std::set<unsigned> Both;
          for (unsigned K : Ks)
            if (Common->count(K))
              Both.insert(K);
          Common = Both;
        }
      }
      if (!Const && (!Common || Common->empty()))
        continue; // an access nothing bounds
      places(FD, Key, I);
      if (Const && *Const > 0)
        llvm::outs() << "safec-need: " << Key << " " << I << " " << *Const
                     << (Exact ? " exact" : " bound") << "\n";
      if (Common)
        for (unsigned K : *Common)
          llvm::outs() << "safec-needp: " << Key << " " << I << " " << K
                       << "\n";
    }
  });
}

class Action : public WrapperFrontendAction {
public:
  explicit Action(std::unique_ptr<FrontendAction> Inner)
      : WrapperFrontendAction(std::move(Inner)) {}

protected:
  std::unique_ptr<ASTConsumer> CreateASTConsumer(CompilerInstance &CI,
                                                 StringRef File) override {
    std::unique_ptr<ASTConsumer> Inner =
        WrapperFrontendAction::CreateASTConsumer(CI, File);
    if (!Inner)
      return nullptr;
    std::vector<std::unique_ptr<ASTConsumer>> Both;
    Both.push_back(std::make_unique<Consumer>(CI));
    Both.push_back(std::move(Inner));
    return std::make_unique<MultiplexConsumer>(std::move(Both));
  }
};

} // namespace

std::unique_ptr<FrontendAction>
cir::wrapWithSafeCInferBounds(std::unique_ptr<FrontendAction> Inner) {
  return std::make_unique<Action>(std::move(Inner));
}
