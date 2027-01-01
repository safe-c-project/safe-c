-- What a function promises of its result (rules.md, `_Post`): the checker proves the condition at every
-- return of the function, and every caller relies on it. Each function is checked alone, taking the
-- promises of the functions it calls as given, itself included. The theorem is that this is enough:
-- every call that returns gives a result its promise holds for.
namespace SafeC.Post

/-- What a call gives: nothing if it doesn't return. -/
abbrev Calls := Nat → Int → Option Int

structure Prog where
  /-- Function `f` on argument `a`, given what the calls it makes return. -/
  body : Nat → Int → Calls → Option Int
  /-- The `_Post` of `f`, of the argument passed and the result. -/
  post : Nat → Int → Int → Prop

/-- A run with calls at most `n` deep. -/
def run (P : Prog) : Nat → Calls
  | 0 => fun _ _ => none
  | n + 1 => fun f a => P.body f a (run P n)

/-- Every call that returns gives what its function promises. -/
def Holds (P : Prog) (c : Calls) : Prop := ∀ g x r, c g x = some r → P.post g x r

/-- What the checker proves of each function by itself: if the calls it makes keep their promises, so
does it. -/
def Checked (P : Prog) : Prop := ∀ f a c r, Holds P c → P.body f a c = some r → P.post f a r

theorem post_sound {P : Prog} (h : Checked P) : ∀ n, Holds P (run P n)
  | 0 => fun _ _ _ e => by simp [run] at e
  | n + 1 => fun g x r e => h g x (run P n) r (post_sound h n) e

end SafeC.Post
