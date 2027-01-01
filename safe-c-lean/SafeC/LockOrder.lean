-- Lock order (rules.md, SC0053): a thread that holds one lock takes another only if the first is declared
-- to come before it. The main theorem is that threads whose functions all pass the check can't deadlock:
-- as long as one of them isn't finished, one of them can go on.
-- A function is checked alone. What a caller needs to know about it is `takes f`, the locks that it or
-- anything it calls may take, which the checker records next to the function (and between files).
namespace SafeC.LockOrder

inductive Op where
  | lock (l : Nat)
  | unlock (l : Nat)
  | call (f : Nat)

structure Prog where
  body : Nat → List Op
  takes : Nat → List Nat
  /-- The declared order, `_Acquired_before` and `_Acquired_after`, with what follows from it. -/
  before : Nat → Nat → Bool

/-- What the checker refuses; each can be turned off, to show that it is needed. -/
structure Rules where
  /-- A lock is taken only after the ones held. -/
  order : Bool
  /-- So are the locks that a called function may take. -/
  calls : Bool
  /-- A function gives back what it took. -/
  ends : Bool

def Rules.full : Rules := ⟨true, true, true⟩

/-- Function `f`'s body, with `H` the locks it holds. -/
def chk (R : Rules) (P : Prog) (f : Nat) : List Nat → List Op → Bool
  | H, [] => !R.ends || H.isEmpty
  | H, .lock l :: k => (!R.order || H.all (P.before · l)) && (P.takes f).contains l && chk R P f (l :: H) k
  | H, .unlock l :: k => H.contains l && chk R P f (H.erase l) k
  | H, .call g :: k => (!R.calls || (P.takes g).all fun l => H.all (P.before · l)) &&
      (P.takes g).all (P.takes f).contains && chk R P f H k

/-- The locks and unlocks of a run, with calls included down to depth `n`. -/
def flat (P : Prog) (n : Nat) : List Op → List Op
  | [] => []
  | .lock l :: k => .lock l :: flat P n k
  | .unlock l :: k => .unlock l :: flat P n k
  | .call g :: k => (match n with | 0 => [] | m + 1 => flat P m (P.body g)) ++ flat P n k
termination_by ops => (n, ops.length)

/-- What a run needs at each step: the order, and nothing held at the end. -/
def good (P : Prog) : List Nat → List Op → Prop
  | H, [] => H = []
  | H, .lock l :: k => (∀ h ∈ H, P.before h l) ∧ good P (l :: H) k
  | H, .unlock l :: k => l ∈ H ∧ good P (H.erase l) k
  | _, .call _ :: _ => False

/-! ## Threads -/

structure Thread where
  held : List Nat
  rest : List Op

def Thread.ok (P : Prog) (t : Thread) : Prop := good P t.held t.rest

/-- Can this thread go on? It waits only for a lock that some thread holds. -/
def canGo (ts : List Thread) (t : Thread) : Prop :=
  match t.rest with
  | [] => False
  | .lock l :: _ => ∀ u ∈ ts, l ∉ u.held
  | _ :: _ => True

def Thread.next (t : Thread) : Thread :=
  match t.rest with
  | .lock l :: k => ⟨l :: t.held, k⟩
  | .unlock l :: k => ⟨t.held.erase l, k⟩
  | _ => t

inductive Step : List Thread → List Thread → Prop where
  | mk : canGo (a ++ t :: b) t → Step (a ++ t :: b) (a ++ t.next :: b)

inductive Steps : List Thread → List Thread → Prop where
  | refl : Steps s s
  | tail : Steps s t → Step t u → Steps s u

theorem next_ok {P} {t : Thread} (h : t.ok P) : t.next.ok P := by
  obtain ⟨H, rest⟩ := t
  cases rest with
  | nil => exact h
  | cons o k => cases o with
    | lock l => exact h.2
    | unlock l => exact h.2
    | call g => exact h.elim

theorem steps_ok {P} (s : Steps a b) (h : ∀ t ∈ a, Thread.ok P t) : ∀ t ∈ b, Thread.ok P t := by
  induction s with
  | refl => exact h
  | tail _ st ih =>
    cases st with
    | mk _ =>
      intro t ht
      simp only [List.mem_append, List.mem_cons] at ht ih
      rcases ht with ht | rfl | ht
      · exact ih t (.inl ht)
      · exact next_ok (ih _ (.inr (.inl rfl)))
      · exact ih t (.inr (.inr ht))

/-- A list with a member that satisfies `p` has one of greatest measure. -/
theorem greatest (p : Thread → Prop) (f : Thread → Nat) (ts : List Thread) (h : ∃ t ∈ ts, p t) :
    ∃ t ∈ ts, p t ∧ ∀ u ∈ ts, p u → f u ≤ f t := by
  induction ts with
  | nil => obtain ⟨_, h, _⟩ := h; simp at h
  | cons a ts ih =>
    by_cases ht : ∃ t ∈ ts, p t
    · obtain ⟨t, tm, tp, tg⟩ := ih ht
      by_cases hc : p a ∧ f t < f a
      · refine ⟨a, by simp, hc.1, fun u hu pu => ?_⟩
        rcases List.mem_cons.1 hu with rfl | hu
        · exact Nat.le_refl _
        · have := tg u hu pu; omega
      · refine ⟨t, by simp [tm], tp, fun u hu pu => ?_⟩
        rcases List.mem_cons.1 hu with rfl | hu
        · exact Nat.le_of_not_lt fun h => hc ⟨pu, h⟩
        · exact tg u hu pu
    · obtain ⟨t, tm, tp⟩ := h
      rcases List.mem_cons.1 tm with rfl | tm
      · refine ⟨t, by simp, tp, fun u hu pu => ?_⟩
        rcases List.mem_cons.1 hu with rfl | hu
        · exact Nat.le_refl _
        · exact absurd ⟨u, hu, pu⟩ ht
      · exact absurd ⟨t, tm, tp⟩ ht

/-- The lock a thread is about to take. -/
def wants (t : Thread) : Nat := match t.rest with | .lock l :: _ => l | _ => 0

/-- `rank` is any numbering that the declared order follows. The checker refuses a declared order with a
cycle, and one without a cycle has such a numbering. -/
theorem progress {P} {rank : Nat → Nat} (hr : ∀ a b, P.before a b → rank a < rank b) {ts : List Thread}
    (ok : ∀ t ∈ ts, Thread.ok P t) (left : ∃ t ∈ ts, t.rest ≠ []) : ∃ t ∈ ts, canGo ts t := by
  refine Classical.byContradiction fun no => ?_
  have no : ∀ t ∈ ts, ¬ canGo ts t := fun t tm c => no ⟨t, tm, c⟩
  obtain ⟨t, tm, tr, tg⟩ := greatest (·.rest ≠ []) (fun t => rank (wants t)) ts left
  refine no t tm ?_
  obtain ⟨H, rest⟩ := t
  cases rest with
  | nil => exact absurd rfl tr
  | cons o k => cases o with
    | unlock l => trivial
    | call g => exact (ok _ tm).elim
    | lock l =>
      -- Whoever holds the lock isn't finished, and waits for a later one.
      intro u um hl
      have uo := ok u um
      have un := no u um
      obtain ⟨H', rest'⟩ := u
      cases rest' with
      | nil => simp only [Thread.ok, good] at uo; simp [uo] at hl
      | cons o' k' => cases o' with
        | call g => exact uo.elim
        | unlock l' => exact un trivial
        | lock l' =>
          have h₁ := hr _ _ (uo.1 l hl)
          have h₂ := tg _ um (by simp)
          simp only [wants] at h₂
          omega

/-- A checked function keeps the order in any run, with `H` its own locks and `H₀` its callers'. -/
theorem flat_good {P} (all : ∀ f, chk Rules.full P f [] (P.body f) = true) (n : Nat) :
    ∀ (ops : List Op) (f : Nat) (H H₀ : List Nat) (k : List Op), chk Rules.full P f H ops = true →
      (∀ l ∈ P.takes f, ∀ h ∈ H₀, P.before h l) → good P H₀ k → good P (H ++ H₀) (flat P n ops ++ k) := by
  induction n using Nat.strongRecOn with
  | _ n ihn =>
  intro ops
  induction ops with
  | nil =>
    intro f H H₀ k h _ hk
    simp only [chk, Rules.full, Bool.not_true, Bool.false_or, List.isEmpty_iff] at h
    simpa [flat, h] using hk
  | cons o ops ih =>
    intro f H H₀ k h out hk
    cases o with
    | lock l =>
      simp only [chk, Rules.full, Bool.not_true, Bool.false_or, Bool.and_eq_true, List.all_eq_true,
        List.contains_iff_mem] at h
      simp only [flat, List.cons_append, good]
      refine ⟨fun x hx => ?_, ih f (l :: H) H₀ k h.2 out hk⟩
      rcases List.mem_append.1 hx with hx | hx
      · exact h.1.1 x hx
      · exact out l h.1.2 x hx
    | unlock l =>
      simp only [chk, Bool.and_eq_true, List.contains_iff_mem] at h
      simp only [flat, List.cons_append, good]
      refine ⟨List.mem_append_left _ h.1, ?_⟩
      rw [List.erase_append_left _ h.1]
      exact ih f (H.erase l) H₀ k h.2 out hk
    | call g =>
      simp only [chk, Rules.full, Bool.not_true, Bool.false_or, Bool.and_eq_true, List.all_eq_true,
        List.contains_iff_mem] at h
      have rest := ih f H H₀ k h.2 out hk
      cases n with
      | zero => simpa [flat] using rest
      | succ m =>
        rw [flat, List.append_assoc]
        refine ihn m (Nat.lt_succ_self m) (P.body g) g [] (H ++ H₀) _ (all g) (fun l hl x hx => ?_) rest
        rcases List.mem_append.1 hx with hx | hx
        · exact h.1.1 l hl x hx
        · exact out l (h.1.2 l hl) x hx

/-- A thread that is about to run function `f`. -/
def start (P : Prog) (n f : Nat) : Thread := ⟨[], flat P n (P.body f)⟩

/-- Main theorem: no deadlock. Whatever the threads have done so far, if one isn't finished, one can go on. -/
theorem no_deadlock {P} {rank : Nat → Nat} (hr : ∀ a b, P.before a b → rank a < rank b)
    (all : ∀ f, chk Rules.full P f [] (P.body f) = true) (fs : List Nat) (n : Nat)
    (run : Steps (fs.map (start P n)) ts) (left : ∃ t ∈ ts, t.rest ≠ []) : ∃ t ∈ ts, canGo ts t := by
  refine progress hr (steps_ok run fun t ht => ?_) left
  obtain ⟨f, _, rfl⟩ := List.mem_map.1 ht
  simpa [Thread.ok, start] using flat_good all n (P.body f) f [] [] [] (all f) (by simp) rfl

end SafeC.LockOrder
