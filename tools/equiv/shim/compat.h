#ifndef EQUIV_COMPAT_H
#define EQUIV_COMPAT_H
/* Revisions before GAME_REF became GAME_PTR still spell the overlay GAME_REF. */
#define GAME_REF(T, a) GAME_PTR(T, a)
#endif
