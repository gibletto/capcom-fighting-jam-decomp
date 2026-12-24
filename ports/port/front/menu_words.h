/*
 * menu_words.h  The menus' words in the player's language (menu_words.c)
 */

#ifndef MENU_WORDS_H
#define MENU_WORDS_H

const char* tr(const char* english);    /* itself where there's no translation */
const char* tr_in(const char* where, const char* english);      /* a word that means something else there */
const char* tr_said(const char* english);       /* a message that may have a name or a number in it */
/* once cfj.cfg is read: this platform's menus come in both languages, and start in cfj.cfg's or the system's. A
   platform that never calls it has them in English */
void words_offer(int system_japanese);
int words_offered(void);
int words_japanese(void);
void words_turn(void);                  /* to the other language, kept in cfj.cfg */
const char* words_own(int japanese);    /* a language's name, in its own words */
extern const char words_row[];          /* the setting's name: the same in both, so either player finds it */

#endif
