//Romanian letters are kept in memory as one byte each, so 1 byte = 1 column still holds everywhere.
//The used values (0xF5..0xFE) never appear in valid UTF-8. UTF-8 is converted at the borders:
// file/cutbuf read, writes, keyboard, screen.
//Include after curses.h

#ifdef HAVE_UNISTD_H
#include<unistd.h>
#else
#include"inc/unistd.h"
#endif

#define uni_first 0xF5
#define uni_total 10
#define uni_half 5 //first are lowercase, then uppercase in the same order
#define uni_code(a) ((unsigned char)(a)>=uni_first&&(unsigned char)(a)<uni_first+uni_total)

void uni_init(void);
void uni_detect(const char*,size_t);
size_t uni_encode(char*,size_t);
void uni_decode_inplace(char*,size_t);
char* uni_decode_new(const char*);
ssize_t uni_write(int,const void*,size_t);
bool uni_casecmp(char,char);

#ifndef UNI_NO_CURSES
int uni_wgetch(WINDOW*);
int uni_waddch(WINDOW*,chtype);
int uni_waddnstr(WINDOW*,const char*,int);
int uni_winnstr(WINDOW*,char*,int);

#ifndef UNI_IMPLEMENTATION
#undef wgetch
#undef getch
#undef waddch
#undef addch
#undef mvaddch
#undef mvwaddch
#undef waddnstr
#undef waddstr
#undef addnstr
#undef addstr
#undef mvaddnstr
#undef mvaddstr
#undef mvwaddstr
#undef winnstr
#define wgetch(w) uni_wgetch(w)
#define getch() uni_wgetch(stdscr)
#define waddch(w,c) uni_waddch(w,c)
#define addch(c) uni_waddch(stdscr,c)
#define mvaddch(y,x,c) (move(y,x)==ERR?ERR:uni_waddch(stdscr,c))
#define mvwaddch(w,y,x,c) (wmove(w,y,x)==ERR?ERR:uni_waddch(w,c))
#define waddnstr(w,s,n) uni_waddnstr(w,s,n)
#define waddstr(w,s) uni_waddnstr(w,s,-1)
#define addnstr(s,n) uni_waddnstr(stdscr,s,n)
#define addstr(s) uni_waddnstr(stdscr,s,-1)
#define mvaddnstr(y,x,s,n) (move(y,x)==ERR?ERR:uni_waddnstr(stdscr,s,n))
#define mvaddstr(y,x,s) (move(y,x)==ERR?ERR:uni_waddnstr(stdscr,s,-1))
#define mvwaddstr(w,y,x,s) (wmove(w,y,x)==ERR?ERR:uni_waddnstr(w,s,-1))
#define winnstr(w,s,n) uni_winnstr(w,s,n)
#endif
#endif
