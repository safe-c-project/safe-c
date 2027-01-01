import SafeC.Post
-- What the `_Post` rule needs: a parameter named in it keeps the value the caller passed.
namespace SafeC.Post

/-- `int f(int n) _Post(_Result <= n) { n = n + 1; return n; }`: the value left in `n`, and the result. -/
def bump (a : Int) : Int × Int := (a + 1, a + 1)

/-- Read with the value left in `n`, the condition holds at the return. -/
theorem left_value_holds (a : Int) : (bump a).2 ≤ (bump a).1 := Int.le_refl _

/-- Read with the value passed, as a caller reads it, it doesn't: the checker refuses a change to a
parameter that a `_Post` names. -/
theorem needs_unchanged : ¬ ∀ a, (bump a).2 ≤ a := fun h => absurd (h 0) (by decide)

/-- `int g(int n) _Post(_Result < n) { return g(n); }` passes: a call that doesn't return promises
nothing, and this one never returns. -/
def loop : Prog := ⟨fun _ a c => c 0 a, fun _ a r => r < a⟩

theorem loop_checked : Checked loop := fun _ a _ r hc e => hc 0 a r e

theorem loop_never_returns : ∀ n f a, run loop n f a = none
  | 0, _, _ => rfl
  | n + 1, _, a => loop_never_returns n 0 a

end SafeC.Post
