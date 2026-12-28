#include "uiwire.h"
void draw_size(int w);
void draw_message(const XdMsg *m);
int draw_now(const char *path); /* saves a PPM if there is a path; 1 = some text did not fit so far */
