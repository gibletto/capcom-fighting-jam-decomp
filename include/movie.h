/* The opening movies. */
#ifndef MOVIE_H
#define MOVIE_H

void movie_draw(void);
void movie_draw2(void);
int movie_server(void);
int movie_status_ck(void);
void movie_exit(void);
void movie_exit2(unsigned char sw);
void movie_request(int no, int file_list);
int movie_start(int no);
void movie_reset(void);

#endif
