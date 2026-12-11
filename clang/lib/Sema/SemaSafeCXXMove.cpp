//===--- SemaSafeCXXMove.cpp - Safe C++ use after move -------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// Safe C++ (-fsafe-cxx): after std::move(x), x may not be used until it is
// assigned again.
//
//===----------------------------------------------------------------------===//

#include "SemaSafeCXX.h"
#include "clang/AST/DeclCXX.h"
#include "clang/AST/ExprCXX.h"
#include "clang/Analysis/AnalysisDeclContext.h"
#include "clang/Analysis/CFG.h"
#include "clang/Analysis/FlowSensitive/DataflowWorklist.h"
#include "clang/Basic/DiagnosticSema.h"
#include "clang/Sema/Sema.h"
#include "llvm/ADT/BitVector.h"
#include "llvm/ADT/DenseMap.h"

using namespace clang;

namespace {
// Rust's rule for moves, on local variables: after std::move(x), x may not
// be used until it is assigned again.
class MoveChecker {
  Sema &S;
  AnalysisDeclContext &AC;
  llvm::DenseMap<const VarDecl *, unsigned> Index;
  SmallVector<const VarDecl *, 8> Vars;
  llvm::DenseMap<const Stmt *, unsigned> Moves, Revives;
  llvm::SmallPtrSet<const Expr *, 8> AssignedRefs;
  llvm::DenseMap<unsigned, const Stmt *> MoveSite;
  llvm::SmallPtrSet<const VarDecl *, 4> Reported;

  std::optional<unsigned> tracked(const Expr *E) {
    const auto *DRE = dyn_cast<DeclRefExpr>(E->IgnoreParenImpCasts());
    if (!DRE)
      return std::nullopt;
    const auto *VD = dyn_cast<VarDecl>(DRE->getDecl());
    if (!VD || !VD->isLocalVarDeclOrParm() || VD->getType()->isReferenceType())
      return std::nullopt;
    auto [It, New] = Index.try_emplace(VD, Vars.size());
    if (New)
      Vars.push_back(VD);
    return It->second;
  }

  static bool reinitializes(const CXXMethodDecl *MD) {
    if (!MD || MD->isStatic() || MD->isConst())
      return false;
    if (MD->hasAttr<ReinitializesAttr>())
      return true;
    // libc++ does not mark its containers' clear() [[clang::reinitializes]],
    // and API notes have no key for it, so name it here: clear() with no
    // parameters on a std class empties the object. basic_ios::clear and
    // atomic_flag::clear take a parameter and do not match.
    const auto *RD = MD->getParent();
    return RD->isInStdNamespace() && MD->getIdentifier() &&
           MD->getName() == "clear" && MD->getNumParams() == 0;
  }

  void collect(const Stmt *St) {
    // A variable declared in a loop is a new object on each iteration.
    if (const auto *DS = dyn_cast<DeclStmt>(St)) {
      for (const Decl *D : DS->decls())
        if (const auto *VD = dyn_cast<VarDecl>(D);
            VD && VD->isLocalVarDecl() && !VD->getType()->isReferenceType()) {
          auto [It, New] = Index.try_emplace(VD, Vars.size());
          if (New)
            Vars.push_back(VD);
          Revives[St] = It->second;
        }
      return;
    }
    if (const auto *CE = dyn_cast<CallExpr>(St)) {
      const FunctionDecl *FD = CE->getDirectCallee();
      if (FD && FD->isInStdNamespace() && FD->getIdentifier() &&
          FD->getName() == "move" && CE->getNumArgs() == 1)
        if (auto I = tracked(CE->getArg(0)))
          Moves[St] = *I;
      if (auto A = lifetimes::getAssignmentOperands(CE);
          A && !A->ThroughPointer)
        if (auto I = tracked(A->Obj)) {
          Revives[St] = *I;
          AssignedRefs.insert(A->Obj->IgnoreParenImpCasts());
        }
      // A call to a [[clang::reinitializes]] method acts like an assignment
      // to the object it is called on. The object expression itself is
      // allowed; the call's arguments are still uses.
      if (const auto *MCE = dyn_cast<CXXMemberCallExpr>(CE))
        if (const auto *ME = dyn_cast<MemberExpr>(MCE->getCallee()->IgnoreParens());
            ME && !ME->isArrow() && reinitializes(MCE->getMethodDecl()))
          if (auto I = tracked(MCE->getImplicitObjectArgument())) {
            Revives[St] = *I;
            AssignedRefs.insert(
                MCE->getImplicitObjectArgument()->IgnoreParenImpCasts());
          }
    } else if (const auto *BO = dyn_cast<BinaryOperator>(St);
               BO && BO->getOpcode() == BO_Assign) {
      if (auto I = tracked(BO->getLHS())) {
        Revives[St] = *I;
        AssignedRefs.insert(BO->getLHS()->IgnoreParenImpCasts());
      }
    }
  }

  void transfer(const CFGBlock &B, llvm::BitVector &State, bool Report) {
    for (const CFGElement &E : B) {
      auto CS = E.getAs<CFGStmt>();
      if (!CS)
        continue;
      const Stmt *St = CS->getStmt();
      if (Report)
        if (const auto *DRE = dyn_cast<DeclRefExpr>(St);
            DRE && !AssignedRefs.contains(DRE))
          if (auto It = Index.find(dyn_cast<VarDecl>(DRE->getDecl()));
              It != Index.end() && State.test(It->second) &&
              Reported.insert(It->first).second) {
            S.Diag(DRE->getLocation(), diag::err_safe_cxx_use_after_move)
                << It->first->getName();
            if (const Stmt *M = MoveSite.lookup(It->second))
              S.Diag(M->getBeginLoc(), diag::note_safe_cxx_moved_here);
          }
      if (auto It = Moves.find(St); It != Moves.end()) {
        State.set(It->second);
        MoveSite[It->second] = St;
      }
      if (auto It = Revives.find(St); It != Revives.end())
        State.reset(It->second);
    }
  }

public:
  MoveChecker(Sema &S, AnalysisDeclContext &AC) : S(S), AC(AC) {}

  void run() {
    CFG *Cfg = AC.getCFG();
    if (!Cfg)
      return;
    for (const CFGBlock *B : *Cfg)
      for (const CFGElement &E : *B)
        if (auto CS = E.getAs<CFGStmt>())
          collect(CS->getStmt());
    if (Moves.empty())
      return;
    unsigned N = Vars.size();
    std::vector<llvm::BitVector> Out(Cfg->getNumBlockIDs(), llvm::BitVector(N));
    auto In = [&](const CFGBlock &B) {
      llvm::BitVector State(N);
      for (const CFGBlock *P : B.preds())
        if (P)
          State |= Out[P->getBlockID()];
      return State;
    };
    ForwardDataflowWorklist WL(*Cfg, AC);
    for (const CFGBlock *B : *Cfg)
      WL.enqueueBlock(B);
    while (const CFGBlock *B = WL.dequeue()) {
      llvm::BitVector State = In(*B);
      transfer(*B, State, /*Report=*/false);
      if (State != Out[B->getBlockID()]) {
        Out[B->getBlockID()] = State;
        WL.enqueueSuccessors(B);
      }
    }
    for (const CFGBlock *B : *Cfg) {
      llvm::BitVector State = In(*B);
      transfer(*B, State, /*Report=*/true);
    }
  }
};
} // namespace

void clang::SafeCXXCheckUseAfterMove(Sema &S, AnalysisDeclContext &AC) {
  MoveChecker(S, AC).run();
}
