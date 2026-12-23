/* mister_movie.h  The movie read and decoded ahead of the game on the second CPU (mister_movie.c) */
#ifndef MISTER_MOVIE_H
#define MISTER_MOVIE_H

/* its thread started, and cri_host.c's player given it (movie_ahead) */
void mister_movie_start(void);
/* a netplay session's movie is the state's own: on, nothing is played ahead (called as the game starts again); off, it
   is again */
void mister_movie_hold(int on);

#endif
