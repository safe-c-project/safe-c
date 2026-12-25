// why: The tag tells the compiler which member is live, so it has to be a field of the same struct.
struct value {
  int kind;
  union _Tagged_by(kind) {
    int n _When(0);
    float f _When(1);
  };
};
