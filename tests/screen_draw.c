/* The renderer without the CIC: the screens of test_screens.c go to a buffer. */
#define XD_PREVIEW
#include "../src/renderer.c"
#include "screen_draw.h"
static lv_color_t pixels[1280*480],drawn[1280*16];
static int bad;
static void flush(lv_disp_drv_t *d,const lv_area_t *a,lv_color_t *c)
{
    int y,w=a->x2-a->x1+1;
    for(y=a->y1;y<=a->y2;y++,c+=w) memcpy(pixels+y*W+a->x1,c,(size_t)w*sizeof *c);
    lv_disp_flush_ready(d);
}
void draw_size(int w)
{
    static lv_disp_draw_buf_t buffer;
    static lv_disp_drv_t driver;
    static lv_disp_t *display;
    W=w; H=480;
    if(!display) {
        lv_init();
        lv_disp_draw_buf_init(&buffer,drawn,0,1280*16);
        lv_disp_drv_init(&driver);
        driver.hor_res=1280; driver.ver_res=480; driver.flush_cb=flush; driver.draw_buf=&buffer;
        display=lv_disp_drv_register(&driver);
    }
    driver.hor_res=(lv_coord_t)w;
    lv_disp_drv_update(display,&driver);
}
void draw_message(const XdMsg *m) { XdMsg copy=*m; take(&copy); }
static void check(lv_obj_t *o)
{
    unsigned i;
    if(lv_obj_check_type(o,&lv_label_class)) {
        const char *s=lv_label_get_text(o);
        lv_font_glyph_dsc_t g;
        uint32_t at=0;
        const lv_font_t *f=lv_obj_get_style_text_font(o,0);
        lv_point_t size;
        int space=lv_obj_get_style_text_letter_space(o,0),wrap=space!=0; /* captions of the cards: two lines */
        lv_txt_get_size(&size,s,f,space,0,wrap?lv_obj_get_width(o):LV_COORD_MAX,LV_TEXT_FLAG_NONE);
        if(size.x>lv_obj_get_width(o) || size.y>f->line_height*(wrap?2:1)) { printf("FAIL cut off at %d px: %s\n",W,s); bad=1; }
        while(s[at]) {
            unsigned c=_lv_txt_encoded_next(s,&at);
            if(c=='?' || !lv_font_get_glyph_dsc(f,&g,c,0)) { printf("FAIL not in the font: %s\n",s); bad=1; break; }
        }
    }
    for(i=0;i<lv_obj_get_child_cnt(o);i++) check(lv_obj_get_child(o,i));
}
int draw_now(const char *path)
{
    FILE *f;
    int i;
    draw();
    lv_obj_update_layout(lv_scr_act());
    check(lv_scr_act());
    lv_refr_now(0);
    if(path && (f=fopen(path,"wb"))!=0) {
        fprintf(f,"P6 %d 480 255\n",W);
        for(i=0;i<W*480;i++) {
            lv_color32_t c;
            c.full=lv_color_to32(pixels[i]);
            fputc(c.ch.red,f); fputc(c.ch.green,f); fputc(c.ch.blue,f);
        }
        fclose(f);
    }
    return bad;
}
