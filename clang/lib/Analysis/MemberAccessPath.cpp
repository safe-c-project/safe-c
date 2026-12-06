//===- MemberAccessPath.cpp - A variable and the fields below it ----------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "clang/Analysis/Analyses/MemberAccessPath.h"
#include "clang/AST/Expr.h"
#include "clang/AST/ExprCXX.h"
#include <algorithm>

using namespace clang;

bool clang::pathHasPrefix(const MemberAccessPath &Path,
                          const MemberAccessPath &Prefix) {
  return Path.Root == Prefix.Root &&
         Path.Fields.size() >= Prefix.Fields.size() &&
         std::equal(Prefix.Fields.begin(), Prefix.Fields.end(),
                    Path.Fields.begin());
}

const Expr *clang::ignoreBoundsSafetyWrappers(const Expr *E) {
  while (true) {
    E = E->IgnoreParenImpCasts();
    if (const auto *OVE = dyn_cast<OpaqueValueExpr>(E)) {
      if (!OVE->getSourceExpr())
        return E;
      E = OVE->getSourceExpr();
    } else if (const auto *MSE = dyn_cast<MaterializeSequenceExpr>(E)) {
      E = MSE->getWrappedExpr();
    } else if (const auto *BCE = dyn_cast<BoundsCheckExpr>(E)) {
      E = BCE->getGuardedExpr();
    } else if (const auto *PPE =
                   dyn_cast<BoundsSafetyPointerPromotionExpr>(E)) {
      E = PPE->getPointer();
    } else {
      return E;
    }
  }
}

std::optional<MemberAccessPath> clang::decomposeMemberAccess(
    const Expr *E, llvm::function_ref<const Expr *(const Expr *)> StepThrough,
    llvm::function_ref<const VarDecl *(const VarDecl *)> RootOf,
    bool AllowSubscripts) {
  llvm::SmallVector<const FieldDecl *, 2> Fields;
  // Collected leaf first, with Pos counting fields from the leaf until the
  // path is complete.
  llvm::SmallVector<MemberAccessPath::Subscript, 0> Subscripts;
  E = ignoreBoundsSafetyWrappers(E);
  while (true) {
    if (const auto *ME = dyn_cast<MemberExpr>(E)) {
      const auto *FD = dyn_cast<FieldDecl>(ME->getMemberDecl());
      if (!FD)
        return std::nullopt;
      Fields.push_back(FD);
      E = ignoreBoundsSafetyWrappers(ME->getBase());
      continue;
    }
    // `(*p).f` names the same place as `p->f`.
    if (const auto *UO = dyn_cast<UnaryOperator>(E);
        UO && UO->getOpcode() == UO_Deref && !Fields.empty()) {
      E = ignoreBoundsSafetyWrappers(UO->getSubExpr());
      continue;
    }
    // An element followed by a field, d->a[i].f: the index must name the
    // same element wherever the path is compared, so only a local the
    // caller can see change or a literal is accepted.
    if (const auto *ASE = dyn_cast<ArraySubscriptExpr>(E);
        ASE && AllowSubscripts && !Fields.empty()) {
      const Expr *Idx = ignoreBoundsSafetyWrappers(ASE->getIdx());
      MemberAccessPath::Subscript S{unsigned(Fields.size()), nullptr, 0};
      if (const auto *IL = dyn_cast<IntegerLiteral>(Idx)) {
        if (IL->getValue().getActiveBits() > 62)
          return std::nullopt;
        S.Const = int64_t(IL->getValue().getZExtValue());
      } else if (const auto *DRE = dyn_cast<DeclRefExpr>(Idx)) {
        const auto *VD = dyn_cast<VarDecl>(DRE->getDecl());
        if (!VD || !VD->hasLocalStorage() || !VD->getType()->isIntegerType() ||
            VD->getType().isVolatileQualified())
          return std::nullopt;
        S.Var = VD;
      } else {
        return std::nullopt;
      }
      Subscripts.push_back(S);
      E = ignoreBoundsSafetyWrappers(ASE->getBase());
      continue;
    }
    if (StepThrough && !Fields.empty())
      if (const Expr *Next = StepThrough(E)) {
        E = Next;
        continue;
      }
    break;
  }
  if (Fields.empty())
    return std::nullopt;
  std::reverse(Fields.begin(), Fields.end());
  MemberAccessPath Path;
  Path.Fields = std::move(Fields);
  for (auto &S : Subscripts)
    S.Pos = Path.Fields.size() - S.Pos;
  std::reverse(Subscripts.begin(), Subscripts.end());
  Path.Subscripts = std::move(Subscripts);
  if (isa<CXXThisExpr>(E)) {
    Path.Root = nullptr;
  } else if (const auto *DRE = dyn_cast<DeclRefExpr>(E)) {
    const auto *VD = dyn_cast<VarDecl>(DRE->getDecl());
    if (!VD)
      return std::nullopt;
    Path.Root = RootOf ? RootOf(VD) : VD;
  } else {
    return std::nullopt;
  }
  return Path;
}
