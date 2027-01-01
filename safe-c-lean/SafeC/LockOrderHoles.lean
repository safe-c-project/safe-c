-- Each part of the lock order rule is needed: without it, two accepted threads deadlock.
import SafeC.LockOrder
namespace SafeC.LockOrder

/-- Two threads that wait for each other. -/
def Stuck (ts : List Thread) : Prop := (∃ t ∈ ts, t.rest ≠ []) ∧ ∀ t ∈ ts, ¬ canGo ts t

/-- After both took their first lock, `⟨[0], lock 1 ..⟩` and `⟨[1], lock 0 ..⟩` can't go on. -/
theorem opposite (k k' : List Op) : Stuck [⟨[0], .lock 1 :: k⟩, ⟨[1], .lock 0 :: k'⟩] := by
  refine ⟨⟨_, List.mem_cons_self, by simp⟩, fun t ht c => ?_⟩
  simp only [List.mem_cons, List.not_mem_nil, or_false] at ht
  rcases ht with rfl | rfl <;> simp [canGo] at c

/-- From the start, both threads get there. -/
theorem reach (k k' : List Op) :
    Steps [⟨[], .lock 0 :: .lock 1 :: k⟩, ⟨[], .lock 1 :: .lock 0 :: k'⟩]
      [⟨[0], .lock 1 :: k⟩, ⟨[1], .lock 0 :: k'⟩] := by
  refine .tail (.tail .refl (.mk (a := []) ?_)) (.mk (a := [_]) (b := []) ?_) <;>
    simp [canGo, Thread.next]

/-- Function 0 takes lock 0 and then 1. Function 1 takes them the other way around. Only 0 before 1 is declared. -/
def direct : Prog where
  body | 0 => [.lock 0, .lock 1, .unlock 1, .unlock 0] | 1 => [.lock 1, .lock 0, .unlock 0, .unlock 1] | _ => []
  takes _ := [0, 1]
  before a b := a == 0 && b == 1

theorem needs_order : (∀ f, chk ⟨false, true, true⟩ direct f [] (direct.body f) = true) ∧
    Steps ([0, 1].map (start direct 1)) [⟨[0], [.lock 1, .unlock 1, .unlock 0]⟩, ⟨[1], [.lock 0, .unlock 0, .unlock 1]⟩] ∧
    chk Rules.full direct 1 [] (direct.body 1) = false := by
  refine ⟨fun f => ?_, ?_, rfl⟩
  · match f with | 0 => rfl | 1 => rfl | _ + 2 => rfl
  · simpa [start, direct, flat] using reach _ _

/-- The same, with lock 0 taken inside function 2, which function 1 calls. -/
def hidden : Prog where
  body | 0 => [.lock 0, .lock 1, .unlock 1, .unlock 0] | 1 => [.lock 1, .call 2, .unlock 1]
       | 2 => [.lock 0, .unlock 0] | _ => []
  takes | 2 => [0] | _ => [0, 1]
  before a b := a == 0 && b == 1

theorem needs_calls : (∀ f, chk ⟨true, false, true⟩ hidden f [] (hidden.body f) = true) ∧
    Steps ([0, 1].map (start hidden 1)) [⟨[0], [.lock 1, .unlock 1, .unlock 0]⟩, ⟨[1], [.lock 0, .unlock 0, .unlock 1]⟩] ∧
    chk Rules.full hidden 1 [] (hidden.body 1) = false := by
  refine ⟨fun f => ?_, ?_, rfl⟩
  · match f with | 0 => rfl | 1 => rfl | 2 => rfl | _ + 3 => rfl
  · simpa [start, hidden, flat] using reach _ _

/-- A thread that ends while it holds a lock leaves the next one waiting. -/
def kept : Prog where
  body | 0 => [.lock 0] | _ => []
  takes _ := [0]
  before _ _ := false

theorem needs_ends : (∀ f, chk ⟨true, true, false⟩ kept f [] (kept.body f) = true) ∧
    Steps ([0, 0].map (start kept 1)) [⟨[0], []⟩, ⟨[], [.lock 0]⟩] ∧ Stuck [⟨[0], []⟩, ⟨[], [.lock 0]⟩] := by
  refine ⟨fun f => ?_, ?_, ⟨_, List.mem_cons_of_mem _ List.mem_cons_self, by simp⟩, fun t ht c => ?_⟩
  · match f with | 0 => rfl | _ + 1 => rfl
  · refine .tail .refl ?_
    simp only [start, kept, flat, List.map]
    exact .mk (a := []) (t := ⟨[], [.lock 0]⟩) (by simp [canGo])
  · simp only [List.mem_cons, List.not_mem_nil, or_false] at ht
    rcases ht with rfl | rfl <;> simp [canGo] at c

/-- A declared order with a cycle is no order: 0 before 1 and 1 before 0 accepts both functions of `direct`. -/
theorem needs_acyclic : ∀ f, chk Rules.full { direct with before := fun a b => a != b } f [] (direct.body f) = true := by
  intro f; match f with | 0 => rfl | 1 => rfl | _ + 2 => rfl

end SafeC.LockOrder
