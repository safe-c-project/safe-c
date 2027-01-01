-- Each part of the order-of-evaluation rule is needed: without it, an accepted expression has two results.
import SafeC.EvalOrder
namespace SafeC.EvalOrder
open Expr

/-- Two different results of one expression. -/
def Two (A : Nat → Nat) (e : Expr) : Prop :=
  ∃ m v₁ m₁ v₂ m₂, Run A e m v₁ m₁ ∧ Run A e m v₂ m₂ ∧ (v₁ ≠ v₂ ∨ m₁ ≠ m₂)

def exact (p q : Nat) : Bool := p == q

/-- `p->a++ + q->a` where p is q. -/
def incRead : Expr := op (· + ·) (inc 0) (rd 1)

theorem incRead_two : Two (fun _ => 0) incRead := by
  refine ⟨fun _ => 1, 3, upd (fun _ => 1) 0 2, 2, upd (fun _ => 1) 0 2, ?_, ?_, .inl (by decide)⟩
  · exact ⟨_, _, .opL (.store (l₁ := []) .inc) .rd, .nil⟩
  · exact ⟨_, _, .opR .rd .inc, .step (l₁ := []) .nil⟩

/-- Without the rule for operands, it is accepted. -/
theorem needs_operands : chk ⟨false, true⟩ (fun _ _ => true) incRead = true := rfl

/-- Comparing places by how they are written misses it: `p->a` and `q->a` are two spellings of one object. So
does leaving out a pair such as `p->a` and `*q`. -/
theorem needs_alias : chk Rules.full exact incRead = true := rfl

/-- `i = i++`. -/
def setInc : Expr := asg 0 (inc 0)

theorem setInc_two : Two (fun _ => 0) setInc := by
  refine ⟨fun _ => 1, 1, upd (upd (fun _ => 1) 0 1) 0 2, 1, upd (upd (fun _ => 1) 0 2) 0 1, ?_, ?_, .inr ?_⟩
  · exact ⟨_, _, .asg .inc, .step (l₁ := []) (.step (l₁ := []) .nil)⟩
  · exact ⟨_, _, .asg .inc, .step (l₁ := [_]) (.step (l₁ := []) .nil)⟩
  · intro h; have := congrFun h 0; simp [upd] at this

theorem needs_assign : chk ⟨true, false⟩ (fun _ _ => true) setInc = true := rfl

theorem refused : chk Rules.full (fun _ _ => true) incRead = false ∧ chk Rules.full exact setInc = false := ⟨rfl, rfl⟩

/-- `p->next = q->next = v` is accepted even if p may be q: both store `v`. -/
theorem chain_ok : chk Rules.full (fun _ _ => true) (asg 0 (asg 1 (rd 2))) = true := rfl

/-- `i = f(i++)` is accepted: the increment is finished before the call. -/
theorem call_ok : chk Rules.full (fun _ _ => true) (asg 0 (call id (inc 0))) = true := rfl

end SafeC.EvalOrder
