-- Order of evaluation (rules.md, rule 11; C23 6.5.1p2, J.2 item 34). C doesn't say which operand of `+`
-- runs first, or when the store of `p++` or of an inner `=` happens. The checker refuses an expression
-- in which that could matter. Here every allowed order is a run, and the main theorem is that all runs
-- of an accepted expression give one value and one memory.
-- Two operands run one after the other, in either order, and a pending store may happen at any time
-- after that. A place's address is fixed before the expression starts.
namespace SafeC.EvalOrder

abbrev Mem := Nat → Int

def upd (m : Mem) (a : Nat) (x : Int) : Mem := fun b => if b = a then x else m b

/-- Places are numbers; `A p` is the address place `p` has in this run. -/
inductive Expr where
  | lit (n : Int)
  | rd (p : Nat)
  /-- `a + b`, or two arguments of a call: either side first. -/
  | op (f : Int → Int → Int) (a b : Expr)
  /-- `a && b`, `a, b`: `a` and its stores are finished before `b` starts. -/
  | seq (a b : Expr)
  /-- `p++`: the store may happen later. -/
  | inc (p : Nat)
  /-- `p = e`: the store may happen later. -/
  | asg (p : Nat) (e : Expr)
  /-- `f(a)`: the stores in `a` are finished before the call. -/
  | call (f : Int → Int) (a : Expr)

open Expr

/-- The places read or written. -/
def acc : Expr → List Nat
  | lit _ => []
  | rd p => [p]
  | op _ a b => acc a ++ acc b
  | seq a b => acc a ++ acc b
  | inc p => [p]
  | asg p e => p :: acc e
  | call _ a => acc a

/-- The places written. -/
def wr : Expr → List Nat
  | lit _ | rd _ => []
  | op _ a b => wr a ++ wr b
  | seq a b => wr a ++ wr b
  | inc p => [p]
  | asg p e => p :: wr e
  | call _ a => wr a

/-- The places whose store may still be pending once the value is known. -/
def pend : Expr → List Nat
  | lit _ | rd _ | call _ _ => []
  | op _ a b => pend a ++ pend b
  | seq _ b => pend b
  | inc p => [p]
  | asg p e => p :: pend e

/-- The same, without the stores of `p = q = e`, which all write the value of `e`. -/
def pendOther : Expr → List Nat
  | asg _ e => pendOther e
  | e => pend e

/-- What the checker refuses. Each can be turned off, to show that it is needed (EvalOrderHoles). -/
structure Rules where
  /-- `x + y`: what one side writes, the other doesn't touch. -/
  operands : Bool
  /-- `p = e`: no store of `e` to `p` is pending, unless it writes the same value. -/
  assign : Bool

def Rules.full : Rules := ⟨true, true⟩

/-- `may p q`: can the two places be one object? -/
def apart (may : Nat → Nat → Bool) (ps qs : List Nat) : Bool := ps.all fun p => qs.all fun q => !may p q

def chk (R : Rules) (may : Nat → Nat → Bool) : Expr → Bool
  | lit _ | rd _ | inc _ => true
  | op _ a b => chk R may a && chk R may b && (!R.operands || (apart may (wr a) (acc b) && apart may (wr b) (acc a)))
  | seq a b => chk R may a && chk R may b
  | asg p e => chk R may e && (!R.assign || apart may [p] (pendOther e))
  | call _ a => chk R may a

/-- The pending stores happen, in any order. -/
inductive Drain : List (Nat × Int) → Mem → Mem → Prop where
  | nil : Drain [] m m
  | step : Drain (l₁ ++ l₂) (upd m a x) m' → Drain (l₁ ++ (a, x) :: l₂) m m'

/-- `Ev A e m v m' l`: from `m`, one allowed order gives `v`, leaving `m'` and the stores `l` pending. -/
inductive Ev (A : Nat → Nat) : Expr → Mem → Int → Mem → List (Nat × Int) → Prop where
  | lit : Ev A (lit n) m n m []
  | rd : Ev A (rd p) m (m (A p)) m []
  | opL : Ev A a m va m₁ l₁ → Ev A b m₁ vb m₂ l₂ → Ev A (op f a b) m (f va vb) m₂ (l₁ ++ l₂)
  | opR : Ev A b m vb m₁ l₁ → Ev A a m₁ va m₂ l₂ → Ev A (op f a b) m (f va vb) m₂ (l₁ ++ l₂)
  | seq : Ev A a m va m₁ l₁ → Drain l₁ m₁ m₂ → Ev A b m₂ vb m₃ l₂ → Ev A (seq a b) m vb m₃ l₂
  | inc : Ev A (inc p) m (m (A p)) m [(A p, m (A p) + 1)]
  | asg : Ev A e m v m₁ l → Ev A (asg p e) m v m₁ ((A p, v) :: l)
  | call : Ev A a m v m₁ l → Drain l m₁ m₂ → Ev A (call f a) m (f v) m₂ []
  | store : Ev A e m v m₁ (l₁ ++ (a, x) :: l₂) → Ev A e m v (upd m₁ a x) (l₁ ++ l₂)

/-- The whole expression statement: a run, then the stores still pending. -/
def Run (A : Nat → Nat) (e : Expr) (m : Mem) (v : Int) (m' : Mem) : Prop :=
  ∃ m₁ l, Ev A e m v m₁ l ∧ Drain l m₁ m'

mutual
/-- The value, left to right with every store at once. -/
def V (A : Nat → Nat) : Expr → Mem → Int
  | lit n, _ => n
  | rd p, m => m (A p)
  | op f a b, m => f (V A a m) (V A b m)
  | seq a b, m => V A b (F A a m)
  | inc p, m => m (A p)
  | asg _ e, m => V A e m
  | call f a, m => f (V A a m)
/-- The memory afterwards. -/
def F (A : Nat → Nat) : Expr → Mem → Mem
  | lit _, m | rd _, m => m
  | op _ a b, m => F A b (F A a m)
  | seq a b, m => F A b (F A a m)
  | inc p, m => upd m (A p) (m (A p) + 1)
  | asg p e, m => upd (F A e m) (A p) (V A e m)
  | call _ a, m => F A a m
end

def At (A : Nat → Nat) (ps : List Nat) (x : Nat) : Prop := ∃ p ∈ ps, A p = x

theorem At.append {A ps qs x} : At A (ps ++ qs) x ↔ At A ps x ∨ At A qs x := by
  simp only [At, List.mem_append]
  constructor
  · rintro ⟨p, h | h, e⟩
    · exact .inl ⟨p, h, e⟩
    · exact .inr ⟨p, h, e⟩
  · rintro (⟨p, h, e⟩ | ⟨p, h, e⟩)
    · exact ⟨p, .inl h, e⟩
    · exact ⟨p, .inr h, e⟩

theorem At.cons {A p ps x} : At A (p :: ps) x ↔ A p = x ∨ At A ps x := by
  simp [At]

theorem wr_acc {A x} : ∀ e, At A (wr e) x → At A (acc e) x
  | lit _, h | rd _, h => by obtain ⟨_, h, _⟩ := h; simp [wr] at h
  | inc _, h => h
  | call _ a, h => wr_acc a h
  | op _ a b, h | seq a b, h => by
    simp only [wr, acc, At.append] at *
    exact h.imp (wr_acc a) (wr_acc b)
  | asg _ e, h => by
    simp only [wr, acc, At.cons] at *
    exact h.imp id (wr_acc e)

theorem pend_wr {A x} : ∀ e, At A (pend e) x → At A (wr e) x
  | lit _, h | rd _, h | call _ _, h => by obtain ⟨_, h, _⟩ := h; simp [pend] at h
  | inc _, h => h
  | op _ a b, h => by
    simp only [wr, pend, At.append] at *
    exact h.imp (pend_wr a) (pend_wr b)
  | seq a b, h => by
    simp only [wr, pend, At.append] at *
    exact .inr (pend_wr b h)
  | asg _ e, h => by
    simp only [wr, pend, At.cons] at *
    exact h.imp id (pend_wr e)

/-- An expression changes only what it writes. -/
theorem F_frame {A x} : ∀ e m, ¬ At A (wr e) x → F A e m x = m x
  | lit _, _, _ | rd _, _, _ => by simp [F]
  | op _ a b, m, h | seq a b, m, h => by
    simp only [wr, At.append, not_or] at h
    simp only [F]
    rw [F_frame b _ h.2, F_frame a _ h.1]
  | inc p, m, h => by
    simp only [wr, At.cons, not_or] at h
    simp [F, upd, Ne.symm h.1]
  | asg p e, m, h => by
    simp only [wr, At.cons, not_or] at h
    simp [F, upd, Ne.symm h.1, F_frame e m h.2]
  | call _ a, m, h => by simpa [F] using F_frame a m h

/-- It depends only on what it reads. -/
theorem same {A} : ∀ e (m n : Mem), (∀ x, At A (acc e) x → m x = n x) →
    V A e m = V A e n ∧ ∀ x, m x = n x → F A e m x = F A e n x
  | lit _, _, _, _ => by simp [V, F]
  | rd p, m, n, h => by simpa [V, F] using h (A p) ⟨p, by simp [acc], rfl⟩
  | inc p, m, n, h => by
    have := h (A p) ⟨p, by simp [acc], rfl⟩
    refine ⟨by simpa [V] using this, fun x hx => ?_⟩
    simp [F, upd, this, hx]
  | op f a b, m, n, h => by
    simp only [acc, At.append] at h
    have ha := same a m n fun x hx => h x (.inl hx)
    have hb := same b m n fun x hx => h x (.inr hx)
    have hb' := same b (F A a m) (F A a n) fun x hx => ha.2 x (h x (.inr hx))
    exact ⟨by simp [V, ha.1, hb.1], fun x hx => by simpa [F] using hb'.2 x (ha.2 x hx)⟩
  | seq a b, m, n, h => by
    simp only [acc, At.append] at h
    have ha := same a m n fun x hx => h x (.inl hx)
    have hb := same b (F A a m) (F A a n) fun x hx => ha.2 x (h x (.inr hx))
    exact ⟨by simpa [V] using hb.1, fun x hx => by simpa [F] using hb.2 x (ha.2 x hx)⟩
  | asg p e, m, n, h => by
    simp only [acc, At.cons] at h
    have he := same e m n fun x hx => h x (.inr hx)
    refine ⟨by simpa [V] using he.1, fun x hx => ?_⟩
    simp [F, upd, he.1, he.2 x hx]
  | call f a, m, n, h => by
    have ha := same a m n h
    exact ⟨by simp [V, ha.1], by simpa [F] using ha.2⟩

/-- What holds in the middle of any run: a pending store writes what its place ends up holding. -/
structure Inv (A : Nat → Nat) (e : Expr) (m : Mem) (v : Int) (m₁ : Mem) (l : List (Nat × Int)) : Prop where
  val : v = V A e m
  done : ∀ x, (∀ y, (x, y) ∉ l) → m₁ x = F A e m x
  later : ∀ x y, (x, y) ∈ l → y = F A e m x
  place : ∀ x y, (x, y) ∈ l → At A (pend e) x
  other : ∀ x y, (x, y) ∈ l → At A (pendOther e) x ∨ y = v

theorem drain_eq {g : Mem} (d : Drain l m₁ m₂) (h : ∀ x, (∀ y, (x, y) ∉ l) → m₁ x = g x)
    (h' : ∀ x y, (x, y) ∈ l → y = g x) : m₂ = g := by
  induction d with
  | nil => exact funext fun x => h x (by simp)
  | @step l₁ l₂ m a x m' _ ih =>
    have ha := h' a x (by simp)
    refine ih (fun z hz => ?_) (fun z y hy => h' z y (by
      simp only [List.mem_append, List.mem_cons] at *; exact hy.imp id .inr))
    by_cases hza : z = a
    · simp [upd, hza, ha]
    · simp only [upd, hza, ite_false]
      refine h z fun y hy => hz y ?_
      simp only [List.mem_append, List.mem_cons, Prod.mk.injEq] at *
      rcases hy with hy | hy | hy
      · exact .inl hy
      · exact absurd hy.1 hza
      · exact .inr hy

theorem Inv.drain (i : Inv A e m v m₁ l) (d : Drain l m₁ m₂) : m₂ = F A e m := drain_eq d i.done i.later

/-- Off what `e` writes, memory is unchanged even in the middle of a run. -/
theorem Inv.frame (i : Inv A e m v m₁ l) (h : ¬ At A (wr e) x) : m₁ x = m x := by
  rw [i.done x fun y hy => h (pend_wr e (i.place x y hy)), F_frame e m h]

theorem apart_at {may : Nat → Nat → Bool} (hA : ∀ p q, A p = A q → may p q = true)
    (h : apart may ps qs = true) (hp : At A ps x) : ¬ At A qs x := by
  rintro ⟨q, hq, eq⟩
  obtain ⟨p, hp, ep⟩ := hp
  simp only [apart, List.all_eq_true, Bool.not_eq_true'] at h
  exact absurd (hA p q (ep.trans eq.symm)) (by simp [h p hp q hq])

/-- Both orders of two operands that leave each other alone. -/
theorem two {A a b m} (hab : ∀ x, At A (wr a) x → ¬ At A (acc b) x) (hba : ∀ x, At A (wr b) x → ¬ At A (acc a) x) :
    F A b (F A a m) = F A a (F A b m) := by
  funext x
  by_cases ha : At A (wr a) x
  · have hb : ¬ At A (wr b) x := fun h => hab x ha (wr_acc b h)
    rw [F_frame b _ hb]
    exact ((same a (F A b m) m fun y hy => F_frame b m fun h => hba y h hy).2 x (F_frame b m hb)).symm
  · rw [F_frame a (F A b m) ha]
    exact (same b (F A a m) m fun y hy => F_frame a m fun h => hab y h hy).2 x (F_frame a m ha)

/-- `a` ran from `m`, then `b` from where that stopped. -/
theorem Inv.both (ia : Inv A a m va m₁ l₁) (ib : Inv A b m₁ vb m₂ l₂) (hab : ∀ x, At A (wr a) x → ¬ At A (acc b) x) :
    vb = V A b m ∧ (∀ x, (∀ y, (x, y) ∉ l₁ ++ l₂) → m₂ x = F A b (F A a m) x) ∧
      (∀ x y, (x, y) ∈ l₁ ++ l₂ → y = F A b (F A a m) x) := by
  have onB : ∀ x, At A (acc b) x → m₁ x = m x := fun x hx => ia.frame fun h => hab x h hx
  have onB' : ∀ x, At A (acc b) x → m₁ x = F A a m x := fun x hx => by
    rw [onB x hx, F_frame a m fun h => hab x h hx]
  have sb := same b m₁ (F A a m) onB'
  refine ⟨ib.val.trans (same b m₁ m onB).1, fun x hx => ?_, fun x y hy => ?_⟩
  · simp only [List.mem_append, not_or] at hx
    rw [ib.done x fun y => (hx y).2]
    exact sb.2 x (ia.done x fun y => (hx y).1)
  · rcases List.mem_append.1 hy with h | h
    · rw [F_frame b _ fun hb => hab x (pend_wr a (ia.place x y h)) (wr_acc b hb)]
      exact ia.later x y h
    · rw [ib.later x y h]
      exact sb.2 x (onB' x (wr_acc b (pend_wr b (ib.place x y h))))

theorem inv {may : Nat → Nat → Bool} (hA : ∀ p q, A p = A q → may p q = true) (ev : Ev A e m v m₁ l) :
    chk Rules.full may e = true → Inv A e m v m₁ l := by
  induction ev with
  | lit | rd => intro _; exact ⟨by simp [V], by simp [F], by simp, by simp, by simp⟩
  | @inc p m =>
    intro _
    refine ⟨by simp [V], fun x hx => ?_, ?_, ?_, ?_⟩
    · have : x ≠ A p := fun h => hx (m (A p) + 1) (by simp [h])
      simp [F, upd, this]
    all_goals intro x y h; simp only [List.mem_singleton, Prod.mk.injEq] at h; obtain ⟨rfl, rfl⟩ := h
    · simp [F, upd]
    · exact ⟨p, by simp [pend], rfl⟩
    · exact .inl ⟨p, by simp [pendOther, pend], rfl⟩
  | opL _ _ iha ihb =>
    intro h
    simp only [chk, Rules.full, Bool.and_eq_true, Bool.not_true, Bool.false_or] at h
    obtain ⟨⟨ha, hb⟩, hab, _⟩ := h
    have ia := iha ha; have ib := ihb hb
    obtain ⟨hv, hd, hl⟩ := ia.both ib fun x hx => apart_at hA hab hx
    have pl := fun x y h => At.append.2 ((List.mem_append.1 h).imp (ia.place x y) (ib.place x y))
    exact ⟨by simp [V, ia.val, hv], by simpa [F] using hd, by simpa [F] using hl, pl, fun x y h => .inl (pl x y h)⟩
  | opR _ _ ihb iha =>
    intro h
    simp only [chk, Rules.full, Bool.and_eq_true, Bool.not_true, Bool.false_or] at h
    obtain ⟨⟨ha, hb⟩, hab, hba⟩ := h
    have ia := iha ha; have ib := ihb hb
    obtain ⟨hv, hd, hl⟩ := ib.both ia fun x hx => apart_at hA hba hx
    have tw := fun m => two (m := m) (fun x hx => apart_at hA hab hx) (fun x hx => apart_at hA hba hx)
    have pl := fun x y h => At.append.2 ((List.mem_append.1 h).imp (ib.place x y) (ia.place x y)).symm
    exact ⟨by simp [V, ib.val, hv], by simpa [F, tw] using hd, by simpa [F, tw] using hl, pl,
      fun x y h => .inl (pl x y h)⟩
  | seq _ d _ iha ihb =>
    intro h
    simp only [chk, Bool.and_eq_true] at h
    have ia := iha h.1; have ib := ihb h.2
    have := ia.drain d
    subst this
    exact ⟨by simpa [V] using ib.val, by simpa [F] using ib.done, by simpa [F] using ib.later,
      by simpa [pend] using ib.place, fun x y h => .inl (by simpa [pendOther, pend] using ib.place x y h)⟩
  | @asg e m v m₁ l p _ ih =>
    intro h
    simp only [chk, Rules.full, Bool.and_eq_true, Bool.not_true, Bool.false_or] at h
    have i := ih h.1
    refine ⟨by simpa [V] using i.val, fun x hx => ?_, fun x y hy => ?_, fun x y hy => ?_, fun x y hy => ?_⟩
    · have hp : x ≠ A p := fun e => hx v (by simp [e])
      simp only [F, upd, hp, ite_false]
      exact i.done x fun y hy => hx y (by simp [hy])
    · simp only [F, upd]
      rcases List.mem_cons.1 hy with hy | hy
      · obtain ⟨rfl, rfl⟩ := Prod.mk.injEq .. ▸ hy
        simp [i.val]
      · by_cases hp : x = A p
        · simp only [hp, ite_true]
          rcases i.other x y hy with ho | ho
          · exact absurd ho (apart_at hA h.2 ⟨p, by simp, hp.symm⟩)
          · rw [ho, i.val]
        · simp only [hp, ite_false]; exact i.later x y hy
    · simp only [pend, At.cons]
      rcases List.mem_cons.1 hy with hy | hy
      · exact .inl (Prod.mk.inj hy).1.symm
      · exact .inr (i.place x y hy)
    · rcases List.mem_cons.1 hy with hy | hy
      · exact .inr (Prod.mk.inj hy).2
      · simpa [pendOther] using i.other x y hy
  | call _ d ih =>
    intro h
    have i := ih (by simpa [chk] using h)
    have := i.drain d
    exact ⟨by simp [V, i.val], by simp [F, this], by simp, by simp, by simp⟩
  | @store e m v m₁ l₁ a x l₂ _ ih =>
    intro h
    have i := ih h
    have sub : ∀ q, q ∈ l₁ ++ l₂ → q ∈ l₁ ++ (a, x) :: l₂ := fun q hq => by
      simp only [List.mem_append, List.mem_cons] at *; exact hq.imp id .inr
    refine ⟨i.val, fun z hz => ?_, fun z y hy => i.later z y (sub _ hy), fun z y hy => i.place z y (sub _ hy),
      fun z y hy => i.other z y (sub _ hy)⟩
    by_cases hza : z = a
    · simp [upd, hza, i.later a x (by simp)]
    · simp only [upd, hza, ite_false]
      refine i.done z fun y hy => hz y ?_
      simp only [List.mem_append, List.mem_cons, Prod.mk.injEq] at *
      rcases hy with hy | hy | hy
      · exact .inl hy
      · exact absurd hy.1 hza
      · exact .inr hy

/-- Main theorem: if `may` holds for every two places that are one object, all orders of an accepted
expression give the same value and leave the same memory. -/
theorem order_sound {may : Nat → Nat → Bool} (hA : ∀ p q, A p = A q → may p q = true)
    (h : chk Rules.full may e = true) (r₁ : Run A e m v₁ m₁) (r₂ : Run A e m v₂ m₂) : v₁ = v₂ ∧ m₁ = m₂ := by
  obtain ⟨_, _, e₁, d₁⟩ := r₁
  obtain ⟨_, _, e₂, d₂⟩ := r₂
  have i₁ := inv hA e₁ h; have i₂ := inv hA e₂ h
  exact ⟨i₁.val.trans i₂.val.symm, (i₁.drain d₁).trans (i₂.drain d₂).symm⟩

end SafeC.EvalOrder
