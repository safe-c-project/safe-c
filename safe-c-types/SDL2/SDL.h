/* SDL2's init, error string and events. Line numbers are SDL 2.30's.
   SDL.h includes its other headers with quote includes ("SDL_video.h"), which
   resolve next to SDL.h and skip the types directories, so there is no types
   file per header; this one includes the real SDL.h and then declares every
   function once, which covers <SDL2/SDL.h> and (through ../SDL.h) <SDL.h>.
   A program that includes <SDL2/SDL_video.h> alone gets no contracts.
   Left out, and why:
   - SDL_CreateRenderer, SDL_CreateWindowAndRenderer and the render calls: a
     renderer holds its window, and a texture its renderer, so freeing them
     in the wrong order is a use after free that no annotation here can name.
   - SDL_GetWindowSurface and the surface calls: the surface is the window's
     and dies with it.
   - SDL_RWFromFile, SDL_LoadWAV, SDL_GL_* and the rest of the API.
   - SDL_CreateWindow and SDL_DestroyWindow: SDL_Quit tears down any window
     still open, so a SDL_DestroyWindow after it is a use after free that an
     _Owned window would let through. */
#pragma once
#include_next <SDL2/SDL.h>
#pragma clang safe_c types
/* SDL_events.h:879: SDL_PollEvent may only be called from the thread that set
   the video mode, and two threads calling it race inside SDL (contract review
   2026-11-30). It needs sdl_events_lock, which the program defines once:
     struct mutex sdl_events_lock = MUTEX_INIT;
   The lock keeps two threads out at once; calling from the video thread is
   still the program's to do. */
#include "mutex.h"
extern struct mutex sdl_events_lock;

/* SDL.h:145 and :224: numbers and global state. */
int SDL_Init(Uint32 flags);
void SDL_Quit(void);

/* SDL_error.h:103 "The returned string is internally allocated and must not be
   freed by the application." It is the thread's error buffer, which the next
   SDL call may overwrite, so copy what is kept. Never NULL: "or an empty
   string if there hasn't been an error message set" (:91). */
const char *SDL_GetError(void) _Until_next_call;

/* SDL_events.h:900 "event the SDL_Event structure to be filled with the next
   event"; "If event is NULL, it simply returns 1 if there is an event in the
   queue" (:876). Returns 1 or 0. */
int SDL_PollEvent(SDL_Event *_Nullable event) _Requires(&sdl_events_lock);

/* No pointers, and any thread may call them. Math and character tests compute from their arguments; SDL_Delay and
   SDL_ThreadID keep nothing. The clock is started by SDL_Init, and only read
   after it. Left out: every call that reads or changes SDL's shared state
   (audio, video, input, hints, logging), and the SDL_Has* tests, which fill
   a table on first use. */
int SDL_abs(int);
int SDL_isalpha(int);
int SDL_isalnum(int);
int SDL_isblank(int);
int SDL_iscntrl(int);
int SDL_isdigit(int);
int SDL_isxdigit(int);
int SDL_ispunct(int);
int SDL_isspace(int);
int SDL_isupper(int);
int SDL_islower(int);
int SDL_isprint(int);
int SDL_isgraph(int);
int SDL_toupper(int);
int SDL_tolower(int);
double SDL_acos(double);
float SDL_acosf(float);
double SDL_asin(double);
float SDL_asinf(float);
double SDL_atan(double);
float SDL_atanf(float);
double SDL_atan2(double, double);
float SDL_atan2f(float, float);
double SDL_ceil(double);
float SDL_ceilf(float);
double SDL_copysign(double, double);
float SDL_copysignf(float, float);
double SDL_cos(double);
float SDL_cosf(float);
double SDL_exp(double);
float SDL_expf(float);
double SDL_fabs(double);
float SDL_fabsf(float);
double SDL_floor(double);
float SDL_floorf(float);
double SDL_trunc(double);
float SDL_truncf(float);
double SDL_fmod(double, double);
float SDL_fmodf(float, float);
double SDL_log(double);
float SDL_logf(float);
double SDL_log10(double);
float SDL_log10f(float);
double SDL_pow(double, double);
float SDL_powf(float, float);
double SDL_round(double);
float SDL_roundf(float);
long SDL_lround(double);
long SDL_lroundf(float);
double SDL_scalbn(double, int);
float SDL_scalbnf(float, int);
double SDL_sin(double);
float SDL_sinf(float);
double SDL_sqrt(double);
float SDL_sqrtf(float);
double SDL_tan(double);
float SDL_tanf(float);
SDL_threadID SDL_ThreadID(void);
void SDL_Delay(Uint32);
Uint32 SDL_GetTicks(void);
Uint64 SDL_GetTicks64(void);
Uint64 SDL_GetPerformanceCounter(void);
Uint64 SDL_GetPerformanceFrequency(void);
