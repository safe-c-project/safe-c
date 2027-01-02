//===--- SafeCLockOrder.h - Locks are taken in a declared order -*- C++ -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// A thread that holds one lock takes another only if the first is declared to
// come before it ('_Acquired_before', '_Acquired_after'), so no two threads
// can wait for each other forever (safe-c-lean/SafeC/LockOrder.lean,
// 'no_deadlock'). This class answers what that needs: which lock comes before
// which, and which locks a call may take. SafeCOwnership.cpp, which knows the
// locks held at each point, asks it.
//
// Which locks a function may take:
//  - 'static', with its body here: what its body and the functions it calls take.
//  - any other: what its declaration says, in '_Acquires' and '_Excludes'.
//    checkDefinition holds its definition to that, and the link check holds
//    every file to the same declaration.
//  - called through a pointer: none. A function that takes a lock has its
//    address taken only as an argument to a function that calls it before
//    returning or starts a thread with it: an '__unsafe' function, or a
//    library function known to (safec::callsFunctionAtOnce). That call may
//    take what it takes. A library function that may keep it ('atexit',
//    'signal') would call it later, with any lock held.
//
//===----------------------------------------------------------------------===//

#ifndef CLANG_LIB_CIR_FRONTENDACTION_SAFECLOCKORDER_H
#define CLANG_LIB_CIR_FRONTENDACTION_SAFECLOCKORDER_H

#include "SafeCOwnershipRules.h"
#include "clang/AST/RecursiveASTVisitor.h"
#include "llvm/ADT/SetVector.h"

namespace clang::safec_ownership {

inline bool isLockVar(const VarDecl *V) {
  return V && V->hasGlobalStorage() && !V->getTLSKind();
}
inline bool isLockType(QualType T) {
  const RecordDecl *RD = T->getAsRecordDecl();
  return RD && RD->hasAttr<CapabilityAttr>();
}

/// The global lock an attribute's or a call's argument names ('lock' or '&lock').
inline const VarDecl *namedLock(const Expr *E) {
  E = E->IgnoreParenImpCasts();
  if (const auto *U = dyn_cast<UnaryOperator>(E); U && U->getOpcode() == UO_AddrOf)
    E = U->getSubExpr()->IgnoreParenImpCasts();
  const auto *DRE = dyn_cast<DeclRefExpr>(E);
  const auto *V = DRE ? dyn_cast<VarDecl>(DRE->getDecl()) : nullptr;
  return isLockVar(V) && !isa<ParmVarDecl>(V) ? V->getCanonicalDecl() : nullptr;
}

class LockOrder {
public:
  using LockSet = llvm::SmallSetVector<const VarDecl *, 4>;

  explicit LockOrder(FileRules &R) : R(R) {
    for (Decl *D : R.Ctx.getTranslationUnitDecl()->decls())
      if (auto *V = dyn_cast<VarDecl>(D))
        declared(V);
    for (auto &[L, At] : DeclaredAt)
      if (comesBefore(L, L))
        R.error(At, SafeCRule::LockOrder,
                "'" + L->getNameAsString() +
                    "' is declared to come before itself, through the order of "
                    "the other locks; remove one '_Acquired_before' or "
                    "'_Acquired_after' of the circle");
  }

  /// Is A declared to be taken before B, by itself or through other locks?
  bool comesBefore(const VarDecl *A, const VarDecl *B) const {
    llvm::SmallPtrSet<const VarDecl *, 8> Seen;
    SmallVector<const VarDecl *, 8> Work{A};
    while (!Work.empty()) {
      auto It = After.find(Work.pop_back_val());
      if (It == After.end())
        continue;
      for (const VarDecl *L : It->second) {
        if (L == B)
          return true;
        if (Seen.insert(L).second)
          Work.push_back(L);
      }
    }
    return false;
  }

  /// The global locks that a call to F may take, whatever its arguments are.
  const LockSet &takes(const FunctionDecl *F) {
    F = F->getCanonicalDecl();
    if (auto It = Takes.find(F); It != Takes.end())
      return It->second;
    // All functions reached, then the union: recursion needs no special case.
    LockSet Out;
    llvm::SmallSetVector<const FunctionDecl *, 8> Reached;
    Reached.insert(F);
    for (unsigned I = 0; I != Reached.size(); ++I) {
      const FunctionDecl *G = Reached[I];
      promised(G, Out);
      if (!G->isExternallyVisible())
        if (const Body *B = body(G)) {
          Out.insert(B->Takes.begin(), B->Takes.end());
          Reached.insert(B->Calls.begin(), B->Calls.end());
        }
    }
    return Takes[F] = std::move(Out);
  }

  /// What callers in other files are told about F is true, and no function
  /// whose address F keeps takes a lock.
  void checkDefinition(const FunctionDecl *F) {
    const Body *B = body(F);
    if (!B)
      return;
    checkKept(*B);
    if (!F->isExternallyVisible() || F->isMain())
      return;
    LockSet Told, Does = B->Takes;
    promised(F, Told);
    for (const FunctionDecl *G : B->Calls) {
      const LockSet &T = takes(G);
      Does.insert(T.begin(), T.end());
    }
    for (const VarDecl *L : Does)
      if (!Told.contains(L))
        return R.error(F->getLocation(), SafeCRule::LockOrder,
                       "'" + F->getNameAsString() + "' takes '" +
                           L->getNameAsString() +
                           "', and its callers in other files have to know; declare it "
                           "'_Excludes(&" +
                           L->getNameAsString() +
                           ")', or make it 'static' if it is only called here");
  }

  /// A global's initializer keeps the functions it names.
  void checkInitializer(const VarDecl *V) {
    if (!V->getInit())
      return;
    Body B;
    Walk(*this, B).TraverseStmt(const_cast<Expr *>(V->getInit()));
    checkKept(B);
  }

private:
  struct Body {
    LockSet Takes;
    llvm::SmallSetVector<const FunctionDecl *, 8> Calls;
    /// Every place a function is named, and the ones that are calls of it. A
    /// call with counted pointers lists its arguments before the call itself,
    /// so which is which is known only after the walk.
    llvm::SmallSetVector<const DeclRefExpr *, 4> Named;
    llvm::SmallPtrSet<const DeclRefExpr *, 8> Called;
    /// The library function that one of them is passed to, and may keep.
    llvm::SmallDenseMap<const DeclRefExpr *, const FunctionDecl *, 2> KeptBy;
  };

  struct Walk : RecursiveASTVisitor<Walk> {
    LockOrder &O;
    Body &B;
    Walk(LockOrder &O, Body &B) : O(O), B(B) {}

    static const DeclRefExpr *functionNamed(const Expr *E) {
      E = E->IgnoreParenCasts();
      // (An argument of a call with counted pointers is kept in one of these.)
      while (const auto *O = dyn_cast<OpaqueValueExpr>(E)) {
        if (!O->getSourceExpr())
          return nullptr;
        E = O->getSourceExpr()->IgnoreParenCasts();
      }
      if (const auto *U = dyn_cast<UnaryOperator>(E); U && U->getOpcode() == UO_AddrOf)
        E = U->getSubExpr()->IgnoreParenCasts();
      const auto *DRE = dyn_cast<DeclRefExpr>(E);
      return DRE && isa<FunctionDecl>(DRE->getDecl()) ? DRE : nullptr;
    }
    void call(const DeclRefExpr *DRE) {
      B.Called.insert(DRE);
      B.Calls.insert(cast<FunctionDecl>(DRE->getDecl())->getCanonicalDecl());
    }
    bool VisitCallExpr(CallExpr *C) {
      const DeclRefExpr *Name = functionNamed(C->getCallee());
      if (!Name)
        return true;
      call(Name);
      const auto *F = cast<FunctionDecl>(Name->getDecl());
      for (const FunctionDecl *D : F->redecls())
        for (const auto *A : D->specific_attrs<AcquireCapabilityAttr>())
          for (const Expr *E : A->args())
            if (const auto *DRE = dyn_cast<DeclRefExpr>(E->IgnoreParenImpCasts()))
              if (const auto *P = dyn_cast<ParmVarDecl>(DRE->getDecl());
                  P && P->getFunctionScopeIndex() < C->getNumArgs())
                if (const VarDecl *L = namedLock(C->getArg(P->getFunctionScopeIndex())))
                  B.Takes.insert(L);
      for (unsigned I = 0; I != C->getNumArgs(); ++I)
        if (const DeclRefExpr *DRE = functionNamed(C->getArg(I))) {
          if (O.callsAtOnce(F, I))
            call(DRE);
          else if (!O.R.mine(F))
            B.KeptBy[DRE] = F;
        }
      return true;
    }
    bool VisitDeclRefExpr(DeclRefExpr *DRE) {
      if (isa<FunctionDecl>(DRE->getDecl()))
        B.Named.insert(DRE);
      return true;
    }
    bool VisitVarDecl(VarDecl *V) {
      if (const auto *A = V->getAttr<CleanupAttr>())
        B.Calls.insert(A->getFunctionDecl()->getCanonicalDecl());
      return true;
    }
  };

  /// May F be passed, as argument Param, a function that takes locks? Yes if
  /// it calls it before returning or starts a thread with it: one vouched
  /// for, or a library function known to.
  bool callsAtOnce(const FunctionDecl *F, unsigned Param) const {
    return FileRules::trusted(F) || (!R.mine(F) && safec::callsFunctionAtOnce(F, Param));
  }

  const Body *body(const FunctionDecl *F) {
    const FunctionDecl *Def = F->getDefinition();
    // (The lock and unlock functions themselves: their attributes say it all.)
    if (!Def || llvm::any_of(Def->redecls(), [](const FunctionDecl *D) {
          return D->hasAttr<NoThreadSafetyAnalysisAttr>();
        }))
      return nullptr;
    auto [It, New] = Bodies.try_emplace(Def);
    if (New) {
      It->second = std::make_unique<Body>();
      Body &B = *It->second;
      Walk(*this, B).TraverseStmt(Def->getBody());
      return &B;
    }
    return It->second.get();
  }

  void checkKept(const Body &B) {
    for (const DeclRefExpr *DRE : B.Named) {
      if (B.Called.contains(DRE))
        continue;
      const auto *F = cast<FunctionDecl>(DRE->getDecl());
      bool Acquires = llvm::any_of(F->redecls(), [](const FunctionDecl *D) {
        return D->hasAttr<AcquireCapabilityAttr>();
      });
      if (!Acquires && takes(F).empty())
        continue;
      std::string Takes = "'" + F->getNameAsString() + "' takes " +
                          (takes(F).empty() ? std::string("a lock")
                                            : "'" + takes(F)[0]->getNameAsString() + "'");
      if (const FunctionDecl *Keeper = B.KeptBy.lookup(DRE))
        R.error(DRE->getLocation(), SafeCRule::LockOrder,
                Takes + ", and '" + Keeper->getNameAsString() +
                    "' may call it later, when that lock or another is held; pass '" +
                    Keeper->getNameAsString() + "' a function that doesn't take a lock");
      else
        R.error(DRE->getLocation(), SafeCRule::LockOrder,
                Takes + ", and a call through a pointer doesn't say so; call it by name, "
                        "or take the lock before the call through the pointer");
    }
  }

  template <typename Attrs> static void add(Attrs As, LockSet &To) {
    for (const auto *A : As)
      for (const Expr *E : A->args())
        if (const VarDecl *L = namedLock(E))
          To.insert(L);
  }
  /// The locks F's declarations say it takes.
  static void promised(const FunctionDecl *F, LockSet &To) {
    for (const FunctionDecl *D : F->redecls()) {
      add(D->specific_attrs<AcquireCapabilityAttr>(), To);
      add(D->specific_attrs<LocksExcludedAttr>(), To);
    }
  }

  void declared(const VarDecl *V) {
    const VarDecl *L = V->getCanonicalDecl();
    auto Each = [&](auto Attrs, bool Before) {
      for (const auto *A : Attrs) {
        if (A->isInherited())
          continue;
        for (const Expr *E : A->args()) {
          const VarDecl *M = isLockVar(V) ? namedLock(E) : nullptr;
          if (!M || !isLockType(V->getType()) || !isLockType(M->getType())) {
            R.error(A->getLocation(), SafeCRule::LockUnknown,
                    "the order of locks is declared only between global locks, by name");
            continue;
          }
          After[Before ? L : M].insert(Before ? M : L);
          DeclaredAt.insert({L, V->getLocation()});
        }
      }
    };
    Each(V->specific_attrs<AcquiredBeforeAttr>(), true);
    Each(V->specific_attrs<AcquiredAfterAttr>(), false);
  }

  FileRules &R;
  /// The locks declared to come directly after each lock.
  llvm::DenseMap<const VarDecl *, LockSet> After;
  llvm::MapVector<const VarDecl *, SourceLocation> DeclaredAt;
  llvm::DenseMap<const FunctionDecl *, std::unique_ptr<Body>> Bodies;
  llvm::DenseMap<const FunctionDecl *, LockSet> Takes;
};

} // namespace clang::safec_ownership

#endif
