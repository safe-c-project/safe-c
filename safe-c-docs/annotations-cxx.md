# Safe C++ annotations

Every annotation Safe C++ (`-fsafe-cxx`) reads. For C, see [Safe C annotations](annotations.md). For `__unsafe`, see
[trusted code](safe-cxx-trusted.md); for how lifetimes are checked, [Safe C++ in detail](safe-cxx-details.md).

[Back to the README](../README.md)

Most C++ doesn't need annotations: std containers, views and smart pointers are already described to the checker
(`safecxx-std.apinotes`), and a class's fields say whether it holds a borrow. You annotate a library you write or
wrap, and a function whose result borrows an argument the default rule does not pick. See the
[Safe C++ guide](safe-cxx.md) for the rules these feed.

<!-- generated:annotations-cxx -->
| Annotation | Meaning | In Rust | Example | API notes | Written in | From |
|---|---|---|---|---|---|---|
| `[[gsl::Owner]]` | a container: owns what it holds; a reference or iterator into it borrows it, and a non-const method ends those borrows. A promise that it checks its bounds | `Vec<T>` | `template <class T> struct [[gsl::Owner]] small_vec { T &operator[](int i); int size() const; };` | `SafeCXXKind: owner` | library header | Clang |
| `[[clang::lifetime_params(a)]]`, `[[clang::lifetime(a)]]` | a view: a class that borrows, with a name for each lifetime it borrows for. Checked code needs it only for two or more lifetimes; a library class needs it if its fields don't show the borrow | `struct S<'a> { r: &'a T }` | `struct [[clang::lifetime_params(a)]] cursor { [[clang::lifetime(a)]] const int &at; };` | none | checked code or library header | Safe C++ |
| `[[gsl::Pointer]]` | the older way to write a view with one lifetime. Many libraries already have it, so it is understood; in new code use `[[clang::lifetime_params(a)]]` | `&'a T`, or a struct with a lifetime | `struct [[gsl::Pointer]] text_ref { const char *data() const; int size() const; };` | `SafeCXXKind: view` | library header | Clang |
| `[[clang::safe_cxx_effect(e)]]` | on an owner's method: `reads` (a borrow of the object survives the call), `keeps_elements` (a reference to an element survives, an iterator does not) or `invalidates`; a non-const method without it invalidates | `&self` versus `&mut self` | `template <class T> struct [[gsl::Owner]] stack { [[clang::safe_cxx_effect(reads)]] const T &top() const; [[clang::safe_cxx_effect(invalidates)]] void push(T v); };` | `SafeCXXEffect:` | library header | Safe C++ |
| `[[clang::trusted_interface]]` | on a class that is neither a container nor a view (an event, an executor): checked code may call its methods, and its fields hold no borrows. On a function: checked code may call it though its parameters do not make it callable | a safe API over `unsafe` code | `class [[clang::trusted_interface]] event { public: void set(); bool is_set() const; }; [[clang::trusted_interface]] int event_count();` | `TrustedInterface: true` | library header | Safe C++ |
| `capability("name")` | on a library's lock class: the same as `[[clang::trusted_interface]]`, so a lock doesn't need a Safe C++ annotation | `Mutex<T>` | `class __attribute__((capability("mutex"))) spin_lock { public: void lock(); void unlock(); };` | none | library header | Clang (Thread Safety Analysis) |
| `[[clang::unsafe_buffer_usage]]` | checked code may not call it; the library's own templates still do | `unsafe fn` | `struct ring { [[clang::unsafe_buffer_usage]] void *raw(); };` | `UnsafeBufferUsage: true` | library header or checked code | Clang (Safe Buffers) |
| `[[clang::thread_access(a)]]` | what threads may do with an object of the class, where the fields do not say: `one_thread` (it stays on one thread), `shared_owner` (it shares its object: movable when that object is shareable), `movable` (it may move to another thread when its type arguments may), `shareable` (several threads may also use it at once) | `!Send`, `Arc<T>`, `Send`, `Sync` | `struct [[clang::thread_access(shareable)]] hit_counter { int hits_; };` | `ThreadAccess:` | library header | Safe C++ |
| `[[clang::lifetimebound]]` | on a parameter: the result borrows it; after a method's parameter list: the result borrows the object | `fn f<'a>(a: &'a T) -> &'a U` | `const int &larger(const int &a [[clang::lifetimebound]], const int &b [[clang::lifetimebound]]) { return a > b ? a : b; }` | `Lifetimebound: true` (on a parameter) | checked code or library header | Clang |
| `[[clang::lifetime_capture_by(x)]]`, `[[clang::lifetime_capture_by_this]]` | on a parameter: the function keeps it in `x` (another parameter) or in the object, which then borrows it | pushing a `&'a T` into a `&mut Vec<&'a T>` | `struct ref_list; void keep_in(ref_list &out, const int &v [[clang::lifetime_capture_by(out)]]); struct int_refs { void add(const int &v [[clang::lifetime_capture_by_this]]); };` | none | checked code or library header | Clang |
| `[[clang::lifetimes(b = p)]]` | which parameter (or `this`, or a lifetime of the method's class) each borrow of the result (`return`, or a lifetime parameter of the result's class) comes from | the lifetimes in a Rust signature | `[[clang::lifetimes(return = a)]] const int &first_of(const int &a, const int &b) { return a; }` | none | checked code or library header | Safe C++ |
| `__unsafe` | a function or class whose body is not checked and that checked code may call: its author vouches for it, and its callers are held to its signature | an `unsafe` block inside a safe function | `__unsafe int low_byte(int x) { return x & 0xff; }` | none | checked code or library header | Safe C++ |

An API notes key says the same as the attribute, for a library whose header you do not edit; the notes file is
read for headers included with `-isystem` under `-fapinotes`. An annotation written in a library header or its notes is
trusted, so in checked code the library annotations are refused.
<!-- end generated:annotations-cxx -->
