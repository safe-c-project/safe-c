//===- SafeCAttrs.cpp - Which attributes Safe C accepts -------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// Applies SafeCAttrs.def to the attributes of declarations, types and
// statements, in Safe C and Safe C++.
//
//===----------------------------------------------------------------------===//

#include "SafeCState.h"
#include "clang/Basic/SourceManager.h"
#include "clang/Sema/ParsedAttr.h"
#include "clang/Sema/Sema.h"
#include "clang/Sema/SemaInternal.h"

using namespace clang;

namespace {
enum class Decision { Yes, Unsafe, Never, Later, Other };
struct AttrRow {
  Decision What;
  StringRef Why;
};
} // namespace

// No 'default:': an attribute with no row has to fail the build.
#pragma clang diagnostic push
#pragma clang diagnostic error "-Wswitch"
static AttrRow rowFor(ParsedAttr::Kind K, bool CXX) {
  switch (K) {
#define ATTR(Kind, C, CXXWhat, Why)                                            \
  case ParsedAttr::AT_##Kind:                                                  \
    return {CXX ? Decision::CXXWhat : Decision::C, Why};
#define CXX_ATTR(Kind, CXXWhat, Why)                                           \
  case ParsedAttr::AT_##Kind:                                                  \
    return CXX ? AttrRow{Decision::CXXWhat, Why}                               \
               : AttrRow{Decision::Other, "C++"};
#define OTHER_ATTR(Kind, For)                                                  \
  case ParsedAttr::AT_##Kind:                                                  \
    return {Decision::Other, For};
#include "clang/Sema/SafeCAttrs.def"
  case ParsedAttr::NoSemaHandlerAttribute:
  case ParsedAttr::IgnoredAttribute:
  case ParsedAttr::UnknownAttribute:
    return {Decision::Yes, ""}; // Clang warns about these, or drops them.
  }
  llvm_unreachable("attribute kind out of range");
}
#pragma clang diagnostic pop

static std::optional<AttrRow> checkedRow(Sema &S, const ParsedAttr &AL) {
  const LangOptions &LO = S.getLangOpts();
  const SourceManager &SM = S.getSourceManager();
  if ((!LO.SafeC && !LO.SafeCXX) ||
      SM.isInSystemHeader(SM.getSpellingLoc(AL.getLoc())))
    return std::nullopt;
  return rowFor(AL.getKind(), LO.CPlusPlus);
}

bool clang::refuseSafeCAttrWithoutRule(Sema &S, const ParsedAttr &AL) {
  std::optional<AttrRow> Row = checkedRow(S, AL);
  if (!Row || (Row->What != Decision::Later && Row->What != Decision::Other))
    return false;
  if (S.safeC().RefusedAttrLocs.insert(AL.getLoc().getRawEncoding()).second)
    S.SafeCDiag(AL.getLoc(), Row->What == Decision::Later
                                 ? "attr-not-in-safe-c"
                                 : "attr-for-another-language")
        << AL.getAttrName()->getName() << Row->Why;
  return !S.inSafeCUnsafeParse() && !S.isInSafeCUnsafeRegion(AL.getLoc());
}

bool clang::refuseSafeCAttr(Sema &S, const Decl *D, const ParsedAttr &AL) {
  std::optional<AttrRow> Row = checkedRow(S, AL);
  if (!Row)
    return false;
  std::string Quoted = ("'" + AL.getAttrName()->getName() + "'").str();
  switch (Row->What) {
  case Decision::Yes:
    return false;
  case Decision::Unsafe:
    if (isSafeCUnsafeDeclForAttr(D)) // what the '__unsafe' is for
      S.noteSafeCUnsafeRegionUsed(AL.getLoc());
    // These run in link order, so possibly before the startup checks Safe C
    // adds (CodeGenModule::emitSafeCTypeSignatures).
    else if (AL.getKind() == ParsedAttr::AT_Constructor ||
             AL.getKind() == ParsedAttr::AT_Destructor)
      S.SafeCDiag(AL.getLoc(), "constructor-needs-unsafe")
          << AL.getAttrName()->getName();
    else
      S.Diag(AL.getLoc(), diag::warn_safe_c_escape) << Quoted;
    return false;
  case Decision::Never:
    S.SafeCDiag(AL.getLoc(), "escape-always") << Quoted << Row->Why;
    return false;
  case Decision::Later:
  case Decision::Other:
    // Its handler must not run: some assume a kind of declaration and crash on
    // another ('swift_async_error' on a plain function). A type attribute has
    // no handler here, and is dropped without a word on a struct.
    return refuseSafeCAttrWithoutRule(S, AL) && !AL.isTypeAttr();
  }
  llvm_unreachable("unknown decision");
}
