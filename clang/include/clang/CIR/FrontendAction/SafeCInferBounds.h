//===- SafeCInferBounds.h - bounds annotations inferred on CIR ------------===//
#ifndef CLANG_CIR_FRONTENDACTION_SAFECINFERBOUNDS_H
#define CLANG_CIR_FRONTENDACTION_SAFECINFERBOUNDS_H
#include <memory>
namespace clang {
class FrontendAction;
} // namespace clang
namespace cir {
/// Run \p Inner, after printing the bounds annotations that ClangIR shows the
/// file's own code needs, one 'safec-infer:' line each (safec-migrate reads
/// them and edits the source).
std::unique_ptr<clang::FrontendAction>
wrapWithSafeCInferBounds(std::unique_ptr<clang::FrontendAction> Inner);
} // namespace cir
#endif
