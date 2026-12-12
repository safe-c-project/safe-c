## What changed

- Fewer wrong errors on safe code (#247, #248, #249): a lambda with no captures can decay to a function pointer or return a view; `std::source_location::file_name()` and `function_name()` can be returned; an element from a view or iterator (`sp.front()`, `sp[0]`, `sv.front()`, `*it`, `v.begin()->second`) can be returned when the view came from the caller.
- Hole closed: returning a reference to a by-value iterator through `++it` or `--it` (`const It &f(It it) { return ++it; }`) compiled. It is now an error.
- Scoped threads: `safe::join` runs threads that borrow from the caller and joins them before it returns (`<safe/thread.hpp>`).
- Lambdas that borrow may be passed to `std::visit`, `std::min`/`std::max` with a comparator, `std::merge` and the set algorithms.
- Parallel execution policies (`std::execution::par`) are refused: they call a borrowing lambda on several threads at once.
- Lock rules (mutex fields, condition variable waits) no longer apply inside `__unsafe` code. Callers are still checked.
- A function that calls a template with errors is still checked; before, its other errors were hidden.
- Clearer errors: a view field error says how to keep the borrow (`[[gsl::Pointer]]` or `lifetime_params`); the null check hint names the variable; the unchecked pointer argument error names the function.
- Docs: marking a third-party library's classes as views or owners with an API notes file, with no changes to the library (adoption-cxx.md, "Libraries you don't control").
- Each release includes a Windows zip of the Safe C++ checker.

## Upgrading

- Code that passes `std::execution::par` or another execution policy to a std algorithm now gets an error. Call the algorithm without a policy.
- A function that calls a template with errors may now report errors of its own that were hidden before.
- `const It &f(It it) { return ++it; }` and similar now get an error. Return the iterator by value.
