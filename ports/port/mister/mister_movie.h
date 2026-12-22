/* mister_movie.h  The movie read and decoded ahead of the game on the second CPU (mister_movie.c) */
#ifndef MISTER_MOVIE_H
#define MISTER_MOVIE_H

/* its thread started, and cri_host.c's player given it (movie_ahead) */
void mister_movie_start(void);

#endif
