struct s1 { const char *__counted_by(N) _Static p; };
struct s2 { struct s1 a; };
struct s3 { struct s2 a; };
struct s4 { struct s3 a; };
struct s5 { struct s4 a; };
struct s6 { struct s5 a; };
struct s7 { struct s6 a; };
struct s8 { struct s7 a; };
struct s9 { struct s8 a; };
