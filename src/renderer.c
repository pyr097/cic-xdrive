/* Draws the rows of the module in the Live Monitor style. No car logic here. */
#include "uiwire.h"
#include "lvgl.h"
#include "car_art.h"
#include <stdio.h>
#include <string.h>

/* The fonts of LVGL, and the letters they lack (letters.c). */
LV_FONT_DECLARE(xd_text_14)
LV_FONT_DECLARE(xd_text_20)
LV_FONT_DECLARE(xd_text_28)
LV_FONT_DECLARE(xd_text_40)
#undef lv_font_montserrat_14
#undef lv_font_montserrat_20
#undef lv_font_montserrat_28
#undef lv_font_montserrat_40
#define lv_font_montserrat_14 xd_text_14
#define lv_font_montserrat_20 xd_text_20
#define lv_font_montserrat_28 xd_text_28
#define lv_font_montserrat_40 xd_text_40

/* The palette of CFW and Live Monitor. */
#define BG 0x071119
#define PANEL 0x0e2233
#define EDGE 0x1d4a66
#define SELECT 0x14384f
#define FOCUS 0x7fd4ff
#define HOT 0xff2a2a
#define ACCENT 0xc0453a
#define CAPTION 0x5fc8f5
#define TEXT 0xeafaff
#define MUTED 0x8fb4c8
#define DANGER 0xff6a5c
#define DANGER_BG 0x2a1416
#define GREEN 0x35d98a
#define AMBER 0xffc04d
#define OFF 0x2c5069
#define INSIDE 0x081722

static char rows[XD_ROWS][XD_TEXT],title[XD_TEXT];
static int style[XD_ROWS],count,focus,page,W,H;
static char car_text[XD_CAR_TEXTS][XD_TEXT];
static int car_kind,switches;

static lv_obj_t *bar(lv_obj_t *p,int x,int y,int w,int h,unsigned bg)
{
    lv_obj_t *o=lv_obj_create(p);
    lv_obj_remove_style_all(o);
    lv_obj_set_pos(o,x,y);
    lv_obj_set_size(o,w,h);
    lv_obj_set_style_bg_color(o,lv_color_hex(bg),0);
    lv_obj_set_style_bg_opa(o,LV_OPA_COVER,0);
    return o;
}
/* A row, button or value card; the chosen one has the red mark. */
static lv_obj_t *card(int x,int y,int w,int h,int on,unsigned fill)
{
    lv_obj_t *o=bar(lv_scr_act(),x,y,w,h,on?SELECT:fill);
    lv_obj_set_style_radius(o,4,0);
    lv_obj_set_style_border_width(o,1,0);
    lv_obj_set_style_border_color(o,lv_color_hex(on?FOCUS:EDGE),0);
    if(on) bar(o,0,0,5,h-2,HOT);
    return o;
}
static int width(const char *s,const lv_font_t *f)
{
    lv_point_t size;
    lv_txt_get_size(&size,s,f,0,0,LV_COORD_MAX,LV_TEXT_FLAG_NONE);
    return size.x;
}
/* One line centred on y, in the largest font up to the given one that fits. */
static lv_obj_t *label(lv_obj_t *p,const char *s,int x,int y,int w,const lv_font_t *f,unsigned fg,int align)
{
    static const lv_font_t *const smaller[]={&lv_font_montserrat_28,&lv_font_montserrat_20,&lv_font_montserrat_14};
    lv_obj_t *l=lv_label_create(p);
    unsigned i;
    for(i=0;i<3 && width(s,f)>w;i++) if(smaller[i]->line_height<f->line_height) f=smaller[i];
    lv_label_set_long_mode(l,LV_LABEL_LONG_DOT);
    lv_label_set_text(l,s);
    lv_obj_set_size(l,w,f->line_height);
    lv_obj_set_pos(l,x,y-f->line_height/2);
    lv_obj_set_style_text_font(l,f,0);
    lv_obj_set_style_text_color(l,lv_color_hex(fg),0);
    lv_obj_set_style_text_align(l,align,0);
    return l;
}
/* Without accents, as the texts up to Italian are drawn; letters: keep them. Never longer than the UTF-8. */
static void plain(char *s,int letters)
{
    static const struct { const char *from,*to; } map[]={
        {"\xc3\xa4","ae"},{"\xc3\xb6","oe"},{"\xc3\xbc","ue"},{"\xc3\x84","Ae"},{"\xc3\x96","Oe"},{"\xc3\x9c","Ue"},{"\xc3\x9f","ss"},
        {"\xc3\xa0","a"},{"\xc3\xa1","a"},{"\xc3\xa2","a"},{"\xc3\xa7","c"},{"\xc3\xa8","e"},{"\xc3\xa9","e"},{"\xc3\xaa","e"},
        {"\xc3\xac","i"},{"\xc3\xad","i"},{"\xc3\xae","i"},{"\xc3\xb1","n"},{"\xc3\xb2","o"},{"\xc3\xb3","o"},{"\xc3\xb4","o"},
        {"\xc3\xb9","u"},{"\xc3\xba","u"},{"\xc3\xbb","u"},{"\xc3\x80","A"},{"\xc3\x89","E"},{"\xe2\x80\x94","-"},
        {"\xc2\xb0","\xc2\xb0"}};
    char *o=s;
    unsigned i;
    while(*s) {
        if(!((unsigned char)*s&0x80)) { *o++=*s++; continue; }
        if(letters && (((unsigned char)*s>=0xc3 && (unsigned char)*s<=0xc5) || (unsigned char)*s==0xd0 || (unsigned char)*s==0xd1)) {
            if(((unsigned char)s[1]&0xc0)!=0x80) { s++; continue; } /* cut in two */
            *o++=*s++; *o++=*s++;
            continue;
        }
        for(i=0;i<sizeof map/sizeof *map;i++) if(!strncmp(s,map[i].from,strlen(map[i].from))) break;
        if(i<sizeof map/sizeof *map) {
            const char *t=map[i].to;
            s+=strlen(map[i].from);
            while(*t) *o++=*t++;
        } else {
            *o++='?';
            for(s++;((unsigned char)*s&0xc0)==0x80;s++) {}
        }
    }
    *o=0;
}
/* Capitals for the letters of all the languages. */
static void upper(char *s)
{
    unsigned char *c=(unsigned char *)s;
    for(;*c;c++) {
        if(*c>='a' && *c<='z') *c-=32;
        if(*c<0xc3 || !c[1]) continue;
        if(*c==0xc3 && c[1]>=0xa0 && c[1]!=0xb7 && c[1]!=0xbf) c[1]-=0x20;
        else if(*c==0xc4 && (c[1]==0x85 || c[1]==0x87 || c[1]==0x99)) c[1]--;
        else if(*c==0xc5 && (c[1]==0x82 || c[1]==0x84 || c[1]==0x9b || c[1]==0xba || c[1]==0xbc)) c[1]--;
        else if(*c==0xd0 && c[1]>=0xb0) c[1]-=0x20;
        else if(*c==0xd1 && c[1]<0x90) { *c=0xd0; c[1]+=0x20; }
        else if(*c==0xd1 && c[1]==0x91) { *c=0xd0; c[1]=0x81; }
        c++;
    }
}
/* "Name: value" and "DTC 1234   Status 08" in two. Returns the value, or NULL. */
static char *split(char *s)
{
    char *v=strstr(s,"   ");
    if(v) { *v=0; return v+3; }
    v=strstr(s,": ");
    if(!v) return NULL;
    if(v>s && v[-1]==' ') v[-1]=0; /* French */
    *v=0;
    return v+2;
}
static void button(int i,int x,int w)
{
    int danger=style[i]==XD_DANGER;
    lv_obj_t *o=card(x,50,w,42,i==focus,danger?DANGER_BG:PANEL);
    label(o,rows[i],8,20,w-18,&lv_font_montserrat_20,danger?DANGER:style[i]==XD_NOTE?MUTED:TEXT,LV_TEXT_ALIGN_CENTER);
}
/* Where the list is, when it does not fit. */
static void scroll(int top,int height,int first,int seen,int total)
{
    int thumb;
    if(total<=seen) return;
    thumb=height*seen/total;
    bar(lv_scr_act(),W-14,top+(height-thumb)*first/(total-seen),4,thumb,FOCUS);
}
/* The rows from the given one on, one below the other. */
static void list(int from,int top)
{
    int i,w=W-48,fit=(H-top-4)/42,n=count-from,at=focus-from;
    int first=at>=fit?at-fit+1:0;
    for(i=first;i<n && i<first+fit;i++) {
        char name[XD_TEXT],*value;
        int k=from+i,wide,right;
        lv_obj_t *o=card(24,top+(i-first)*42,w,38,k==focus,PANEL);
        strcpy(name,rows[k]);
        value=split(name);
        right=value?width(value,&lv_font_montserrat_20)+4:0;
        if(right>w/2) right=w/2;
        wide=w-38-(value?right+12:0);
        label(o,name,18,18,wide,&lv_font_montserrat_20,style[k]==XD_NOTE?MUTED:TEXT,LV_TEXT_ALIGN_LEFT);
        if(value) label(o,value,w-20-right,18,right,&lv_font_montserrat_20,style[k]==XD_STATE?CAPTION:MUTED,LV_TEXT_ALIGN_RIGHT);
    }
    scroll(top,fit*42-4,first,fit,n);
}
/* A reading, like the cards of Live Monitor: caption, value and unit. */
static void reading(int i,int x,int y,int w,int h)
{
    char name[XD_TEXT],*value,*unit=NULL;
    lv_obj_t *o=card(x,y,w,h,i==focus,PANEL),*l;
    bar(o,0,0,w-2,3,i==focus?HOT:ACCENT);
    strcpy(name,rows[i]);
    value=split(name);
    upper(name);
    l=lv_label_create(o);
    lv_obj_set_style_text_font(l,&lv_font_montserrat_14,0);
    lv_obj_set_style_text_color(l,lv_color_hex(CAPTION),0);
    lv_obj_set_style_text_letter_space(l,1,0);
    lv_label_set_long_mode(l,LV_LABEL_LONG_WRAP);
    lv_obj_set_pos(l,14,11);
    lv_obj_set_width(l,w-26);
    lv_label_set_text(l,name);
    if(!value) return;
    if((*value>='0' && *value<='9') || (*value=='-' && value[1])) unit=strchr(value,' ');
    if(unit) *unit++=0;
    label(o,value,14,69,w-30,&lv_font_montserrat_40,TEXT,LV_TEXT_ALIGN_LEFT);
    if(unit) label(o,unit,14,h-14,w-28,&lv_font_montserrat_14,MUTED,LV_TEXT_ALIGN_RIGHT);
}

/* An on/off switch, like the ones of Live Monitor. */
static void toggle(lv_obj_t *p,int x,int y,int on)
{
    lv_obj_t *o=bar(p,x,y-14,56,28,on?HOT:OFF),*knob=bar(o,on?31:3,3,22,22,on?0xffffff:MUTED);
    lv_obj_set_style_radius(o,14,0);
    lv_obj_set_style_radius(knob,11,0);
}
/* The car, taken out of its runs only when it changes. */
static void car_image(int x,int y,int large)
{
    static uint8_t data[1024+CAR_LARGE_W*CAR_LARGE_H]; /* 256 colours, then a byte for each point */
    static lv_img_dsc_t image;
    static int drawn=-1;
    lv_obj_t *o;
    if(drawn!=car_kind*2+large) {
        const uint32_t *color=large?car_large_color[car_kind]:car_small_color[car_kind];
        const unsigned char *run=large?car_large:car_small;
        unsigned colors=large?CAR_LARGE_COLORS:CAR_SMALL_COLORS,size=large?sizeof car_large:sizeof car_small,i;
        uint8_t *out=data+1024;
        memset(data,0,1024);
        for(i=0;i<colors;i++) {
            lv_color32_t c;
            c.full=color[i];
            memcpy(data+i*4,&c,4);
        }
        for(i=0;i<size;i+=2) { memset(out,run[i+1],run[i]); out+=run[i]; }
        image.header.always_zero=0;
        image.header.cf=LV_IMG_CF_INDEXED_8BIT;
        image.header.w=large?CAR_LARGE_W:CAR_SMALL_W;
        image.header.h=large?CAR_LARGE_H:CAR_SMALL_H;
        image.data_size=(uint32_t)(out-data);
        image.data=data;
        lv_img_cache_invalidate_src(&image);
        drawn=car_kind*2+large;
    }
    o=lv_img_create(lv_scr_act());
    lv_img_set_src(o,&image);
    lv_obj_set_pos(o,x,y);
}
/* A caption with its value below, centred on x. */
static void figure(const char *text,int x,int y,int w)
{
    char name[XD_TEXT],*value;
    lv_obj_t *l;
    strcpy(name,text);
    value=split(name);
    upper(name);
    l=label(lv_scr_act(),name,x-w/2,y,w,&lv_font_montserrat_14,CAPTION,LV_TEXT_ALIGN_CENTER);
    lv_obj_set_style_text_letter_space(l,1,0);
    label(lv_scr_act(),value?value:"",x-w/2,y+27,w,&lv_font_montserrat_28,TEXT,LV_TEXT_ALIGN_CENTER);
}
/* The rows of the module on the main page: 0 state, 1 speed, 2 the change, 3 at startup, 4 faults, 5 transfer
 * case, 6 language, and then what the user should know. */
enum { ROW_SPEED=1, ROW_DRIVE, ROW_AUTO, ROW_LANGUAGE=6, ROW_NOTE };
/* Settings on the left, the car on the right. */
static void main_page(void)
{
    int large=W>=1100,left=large?560:372,x=24+left+16,w=W-x-24,high=(H-60-4*8)/5,i,cw=large?CAR_LARGE_W:CAR_SMALL_W,big;
    const char *sub=count>ROW_NOTE?rows[ROW_NOTE]:car_text[XD_CAR_SUB];
    unsigned color=car_kind==XD_CAR_NONE?MUTED:car_kind==XD_CAR_WAIT?AMBER:GREEN;
    lv_obj_t *o,*s=lv_scr_act();
    for(i=ROW_DRIVE;i<=ROW_LANGUAGE;i++) {
        char name[XD_TEXT],*value;
        int right,sw=i==ROW_DRIVE?switches&XD_DRIVE_SWITCH:i==ROW_AUTO?switches&XD_AUTO_SWITCH:0;
        o=card(24,50+(i-ROW_DRIVE)*(high+8),left,high,i==focus,PANEL);
        strcpy(name,rows[i]);
        value=split(name);
        if(i==ROW_DRIVE) { if(style[i]!=XD_NOTE) value="-"; strcpy(name,"xDrive"); }
        right=sw?56:value?width(value,&lv_font_montserrat_20)+4:0;
        if(right>left/2) right=left/2;
        label(o,name,18,(high-2)/2,left-38-(right?right+12:0),&lv_font_montserrat_20,style[i]==XD_NOTE?MUTED:TEXT,LV_TEXT_ALIGN_LEFT);
        if(sw) toggle(o,left-20-56,(high-2)/2,switches&(i==ROW_DRIVE?XD_DRIVE_ON:XD_AUTO_ON));
        if(i==ROW_AUTO+1 || i==ROW_AUTO+2) { /* these open a page */
            label(o,LV_SYMBOL_RIGHT,left-32,(high-2)/2,16,&lv_font_montserrat_14,CAPTION,LV_TEXT_ALIGN_RIGHT);
            right+=28;
        }
        if(!sw && value) label(o,value,left-20-right,(high-2)/2,right-(i==ROW_AUTO+1?28:0),&lv_font_montserrat_20,MUTED,LV_TEXT_ALIGN_RIGHT);
    }
    o=bar(s,x,50,w,H-60,INSIDE);
    lv_obj_set_style_radius(o,4,0);
    lv_obj_set_style_border_width(o,1,0);
    lv_obj_set_style_border_color(o,lv_color_hex(EDGE),0);
    big=width(car_text[XD_CAR_BIG],&lv_font_montserrat_40)+4;
    label(s,car_text[XD_CAR_BIG],x+20,78,big,&lv_font_montserrat_40,color,LV_TEXT_ALIGN_LEFT);
    if(large) label(s,sub,x+36+big,81,w-56-big,&lv_font_montserrat_20,TEXT,LV_TEXT_ALIGN_LEFT);
    else label(s,sub,x+20,114,w-36,&lv_font_montserrat_20,TEXT,LV_TEXT_ALIGN_LEFT);
    if(count>ROW_NOTE+1) label(s,rows[ROW_NOTE+1],x+20,large?112:138,w-36,&lv_font_montserrat_20,AMBER,LV_TEXT_ALIGN_LEFT);
    car_image(x+(w-cw)/2,large?116:158,large);
    figure(car_text[XD_CAR_FRONT],x+w/4+4,H-66,w/2-16);
    figure(rows[ROW_SPEED],x+w*3/4-4,H-66,w/2-16);
}

static void draw(void)
{
    int i,w,cols,fit,first,top;
    lv_obj_t *s=lv_scr_act();
    lv_obj_clean(s);
    lv_obj_set_style_bg_color(s,lv_color_hex(BG),0);
    lv_obj_set_style_bg_opa(s,LV_OPA_COVER,0);
    lv_obj_clear_flag(s,LV_OBJ_FLAG_SCROLLABLE);
    label(s,title,24,22,W-48,&lv_font_montserrat_20,CAPTION,LV_TEXT_ALIGN_LEFT);
    if(page==XD_MAIN && count>ROW_LANGUAGE) { main_page(); return; }
    if(count<2) { list(0,50); return; }
    w=(W-48-16)/3; /* the buttons across the top */
    button(0,24,w);
    if(page==XD_CONFIRM) {
        if(count>4) button(4,32+w,w);
        for(i=1;i<4 && i<count;i++) {
            label(s,rows[i],42,91+i*42,W-84,&lv_font_montserrat_20,MUTED,LV_TEXT_ALIGN_LEFT);
            bar(s,24,112+i*42,W-48,1,PANEL);
        }
        return;
    }
    button(1,32+w,w);
    if(page==XD_FAULT) {
        if(count>2) button(2,40+2*w,w);
        list(3,104);
        return;
    }
    cols=W>=1100?5:4; /* the knob scrolls the cards */
    w=(W-48-8*(cols-1))/cols;
    top=focus>2?(focus-2)/cols:0;
    fit=(H-104)/124;
    if(fit<1) fit=1;
    first=top>=fit?top-fit+1:0;
    for(i=2+first*cols;i<count && i<2+(first+fit)*cols;i++) {
        int n=i-2-first*cols;
        reading(i,24+(n%cols)*(w+8),104+(n/cols)*124,w,116);
    }
    scroll(104,fit*124-8,first,fit,(count-2+cols-1)/cols);
}
/* One message of the module. Returns 1 when the screen has to be drawn again. */
static int take(XdMsg *m)
{
    m->text[XD_TEXT-1]=0;
    if(m->kind==XD_TITLE) {
        strcpy(title,m->text);
        plain(title,m->style&XD_LETTERS);
        return 1;
    }
    if(m->kind==XD_CAR) {
        if(m->index<0 || m->index>=XD_CAR_TEXTS || m->count<0 || m->count>XD_CAR_WAIT) return 0;
        strcpy(car_text[m->index],m->text);
        plain(car_text[m->index],m->style&XD_LETTERS);
        car_kind=m->count; switches=m->focus;
        return 1;
    }
    if(m->kind!=XD_ROW || m->index<0 || m->index>=XD_ROWS || m->count>XD_ROWS) return 0;
    strcpy(rows[m->index],m->text);
    plain(rows[m->index],m->style&XD_LETTERS);
    style[m->index]=m->style&~XD_LETTERS;
    count=m->count; focus=m->focus; page=m->page;
    return 1;
}

#ifndef XD_PREVIEW
#include "cicfw/gfx.h"
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

static unsigned char *pixels;
static int dirty;
static volatile sig_atomic_t stopped;
static void on_stop(int sig) { (void)sig; stopped=1; }

static void flush(lv_disp_drv_t *d,const lv_area_t *a,lv_color_t *c)
{
    int x,y;
    for(y=a->y1;y<=a->y2;y++) {
        uint32_t *to=(uint32_t *)pixels+(size_t)y*W;
        for(x=a->x1;x<=a->x2;x++,c++) to[x]=c->full|0xFF000000u;
    }
    dirty=1;
    lv_disp_flush_ready(d);
}

static int setup(void)
{
    static lv_disp_draw_buf_t buf;
    static lv_disp_drv_t drv;
    lv_color_t *mem=calloc((size_t)W*24,sizeof *mem);
    pixels=calloc((size_t)W*H,4);
    if(!mem || !pixels) return -1;
    lv_init();
    lv_disp_draw_buf_init(&buf,mem,0,(uint32_t)W*24);
    lv_disp_drv_init(&drv);
    drv.hor_res=W; drv.ver_res=H; drv.draw_buf=&buf; drv.flush_cb=flush;
    return lv_disp_drv_register(&drv)?0:-1;
}

/* A second process gives the display back if this one dies with the overlay open. */
static int guard(const CicFwGfxV1 *gfx,long owner)
{
    while(kill((pid_t)owner,0)==0 || errno==EPERM) usleep(100000);
    return gfx->restore();
}

int main(int argc,char **argv)
{
    const CicFwGfxV1 *gfx=cicfw_gfx_query();
    void *overlay=0;
    int fd,ready=0,redraw=0,status=0,code=0;
    pid_t parent,watch;
    if(!gfx || gfx->abi_major!=CICFW_GFX_ABI_MAJOR || !gfx->open || !gfx->close || !gfx->present || !gfx->restore) return 3;
    if(argc==3 && !strcmp(argv[1],"--guard")) return guard(gfx,atol(argv[2]));
    if(argc!=3) return 2;
    fd=atoi(argv[1]); parent=(pid_t)atol(argv[2]);
    signal(SIGTERM,on_stop);
    fcntl(fd,F_SETFL,O_NONBLOCK);
    fcntl(fd,F_SETFD,FD_CLOEXEC);
    {
        char me[24];
        snprintf(me,sizeof me,"%ld",(long)getpid());
        watch=fork();
        if(watch==0) { execl(argv[0],argv[0],"--guard",me,(char *)0); _exit(127); }
        if(watch<0) return 3;
    }
    while(!stopped && !code && getppid()==parent) {
        XdMsg m;
        while(recv(fd,&m,sizeof m,0)==sizeof m) {
            if(take(&m)) redraw=1;
            else if(m.kind==XD_SHOW && !overlay) {
                int w=800,h=480;
                if(gfx->open(&overlay,&w,&h) || w<=0 || h<=0 || w>4096 || h>2160) { code=4; break; }
                if(!ready) { W=w; H=h; if(setup()) { code=5; break; } ready=1; }
                else if(w!=W || h!=H) { code=5; break; }
                redraw=1; dirty=1;
            } else if(m.kind==XD_HIDE && overlay) {
                if(gfx->close(overlay)) code=4;
                overlay=0;
            }
        }
        if(overlay && !code) {
            if(redraw) { draw(); redraw=0; }
            lv_tick_inc(40);
            lv_timer_handler();
            if(dirty && gfx->present(overlay,pixels,(unsigned)W*4)) code=4;
            dirty=0;
        }
        if(waitpid(watch,&status,WNOHANG)==watch) { code=3; break; }
        usleep(40000);
    }
    if(overlay && gfx->close(overlay)) return 4; /* the guard restores after us */
    kill(watch,SIGKILL);
    waitpid(watch,&status,0);
    return code;
}
#endif
