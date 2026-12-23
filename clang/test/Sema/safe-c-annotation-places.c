// An annotation where nothing reads it is an error: its author believes in a
// rule that is not checked.
// RUN: %clang_cc1 -fsyntax-only -fsafe-c -fbounds-safety -fnullability-safety -Wno-incompatible-pointer-types \
// RUN:   -fnullability-default=nonnull -include safec.h -triple aarch64-linux-gnu -verify -verify-ignore-unexpected=note,warning %s

int *_Owned _Static two(void); // expected-error {{this pointer is already '_Owned', so '_Static' does nothing}}
int _Owned number(void); // expected-error {{'_Owned' does nothing here; it goes on a pointer}}
void byvalue(int _Unchecked x); // expected-error {{'_Unchecked' does nothing here; it goes on a pointer}}
typedef int _Owned oint; // expected-error {{'_Owned' does nothing here}}
int *_Empties result(void); // expected-error {{'_Empties' does nothing here; it goes on a parameter}}
struct f { int *_Resets_pool p; }; // expected-error {{'_Resets_pool' does nothing here; it goes on a parameter}}
int *_Owned_by(nosuch) misspelled(void); // expected-error {{'_Owned_by(nosuch)' names a function that is not declared}}

struct a { int k; union { int x _When(1); double d _When(2); } u; }; // expected-error 2 {{'_When' does nothing here; it goes on a member of a '_Tagged_by' union}}
struct _Tagged_by(k) b { int k; }; // expected-error {{'_Tagged_by' does nothing here; it goes on a union}}
struct c { int k _Tagged_by(k); }; // expected-error {{'_Tagged_by' does nothing here; it goes on a union}}
void until(int *p _Until_next_call); // expected-error {{'_Until_next_call' does nothing here; it goes on a function that returns a pointer}}
_View int viewed(void); // expected-error {{'_View' does nothing here; it goes on a struct}}
enum _Private e { E }; // expected-error {{'_Private' does nothing here; it goes on a struct}}
void send(int p _Send); // expected-error {{'_Send' does nothing here; it goes on an '_Owned' parameter}}

// Where they do belong. The function may be declared after its use.
struct key { char *_Owned_by(key_free) _Nullable data; };
void key_free(char *_Owned_by(key_free) p);
struct shape { int kind; union _Tagged_by(kind) { int i _When(1); double d _When(2); } u; };
char *_Owned _Nullable *table(void);
_Until_next_call const char *_Nullable name(int i);
void move(int *_Owned p _Send);
struct _View span { int n; const char *__counted_by(n) p; };
struct _Private handle { int id; };
struct text { char *_Owned _Nullable s; };
void text_free(struct text *_Empties t);
