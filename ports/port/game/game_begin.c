/* game_begin.c  Linked before the game's objects (game_end.c after them): the bounds of the game's own data and
   bss, which the state's checksum covers (host_main.c). ld keeps input sections in link order. */
char game_data_begin[16] __attribute__((aligned(16))) = { 1 };
char game_bss_begin[16] __attribute__((aligned(16)));
