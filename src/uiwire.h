#ifndef XD_UIWIRE_H
#define XD_UIWIRE_H
#define XD_ROWS 48
#define XD_TEXT 96
enum { XD_ROW = 1, XD_SHOW, XD_HIDE, XD_TITLE };   /* module -> renderer */
enum { XD_MAIN, XD_FAULT, XD_CONFIRM, XD_VTG };    /* page */
enum { XD_NORMAL, XD_NOTE, XD_DANGER, XD_STATE,  /* style: plain, dimmed, red, highlighted value */
       XD_LETTERS=0x100 };                         /* and this bit: keep the accents, the font has them */
typedef struct { int kind, index, count, focus, page, style; char text[XD_TEXT]; } XdMsg;
#endif
