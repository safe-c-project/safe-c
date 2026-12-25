// Safe C's annotations defined away, so that a case of magma.txt also builds as plain C for ASan and UBSan (run.sh, -DPLAIN).
#define _Owned
#define _Nullable
#define _Static
#define _View
#define _Unchecked
#define _Noescape
#define _Tagged_by(f)
#define _When(...)
#define __counted_by(n)
#define __null_terminated
#define __unsafe
#define _Take(p) ({ __typeof__(p) *at_ = &(p); __typeof__(p) was_ = *at_; *at_ = NULL; was_; })
#define _Set(p, n, q, m) ({ __typeof__(p) q_ = (q); __typeof__(n) m_ = (m); (p) = q_; (n) = m_; })
#define _Empties
