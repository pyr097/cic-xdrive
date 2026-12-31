#ifndef XD_UIWIRE_H
#define XD_UIWIRE_H
#define XD_ROWS 48
#define XD_TEXT 96
enum { XD_ROW = 1, XD_SHOW, XD_HIDE, XD_TITLE, XD_CAR };   /* module -> renderer */
/* XD_CAR, the car of the main page: index says which text, count is the drawing and focus the switches. */
enum { XD_CAR_BIG, XD_CAR_SUB, XD_CAR_FRONT, XD_CAR_TEXTS };
enum { XD_CAR_NONE, XD_CAR_AWD, XD_CAR_RWD, XD_CAR_WAIT };           /* what drives; WAIT: a change is pending */
enum { XD_DRIVE_SWITCH=1, XD_DRIVE_ON=2, XD_AUTO_SWITCH=4, XD_AUTO_ON=8 };
enum { XD_MAIN, XD_FAULT, XD_CONFIRM, XD_VTG };    /* page */
enum { XD_NORMAL, XD_NOTE, XD_DANGER, XD_STATE,  /* style: plain, dimmed, red, highlighted value */
       XD_LETTERS=0x100 };                         /* and this bit: keep the accents, the font has them */
typedef struct { int kind, index, count, focus, page, style; char text[XD_TEXT]; } XdMsg;
#endif
