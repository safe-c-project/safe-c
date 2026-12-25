// why: If you kept a pointer to the job, two threads could change it at once. `_Owned` hands the whole job to the other thread.
struct job {
  int id;
};
void send(struct job *_Owned _Send j);
