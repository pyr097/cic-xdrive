/* The controller on the full screen, without the renderer. POSIX only, like the full screen itself. */
#define XD_FULLSCREEN
#include "module.c"
#include <assert.h>
static int left,entered;
static const unsigned char known_language[]={0,1,0,0,0,2}; /* what CFW sends on every entry */
static const unsigned char car_parcel[16]={0xa0,0x5c,0x12,0x08}; /* a Parcel of the CIC starts with a pointer */
void xd_link(BdTransport *t,void (*log)(const char *),int (*go)(void),const volatile int *c) { (void)t;(void)log;(void)go;(void)c; }
void xd_link_own(int on) { (void)on; }
static void quiet(void *ctx,const char *s) { (void)ctx; (void)s; }
static void leave(void *ctx) { (void)ctx; left++; }
static void enter(void *ctx) { (void)ctx; entered++; }
static int bytes(void *ctx,const void *parcel,unsigned char *buf,unsigned cap)
{
    (void)ctx; assert(cap>=8);
    if(parcel==known_language) { memcpy(buf,known_language,6); return 6; }
    memcpy(buf,"\0\0\0\xe7\0\0\0\0",8);
    return 8;
}
static void *posted; static unsigned posted_ms; static int in_front;
static void post(void *app,void *runnable,unsigned ms) { assert(app); posted=runnable; posted_ms=ms; }
/* BMW calls the fifth entry of the table, two after its pointer. */
static void run_posted(void) { void **o=posted; assert(o); posted=NULL; ((void (*)(void *))((void **)o[0])[2])(o); }
static void refresh(void *ctx) { char row[4][CICFW_ROW_MAX]; (void)ctx; if(in_front) ui_rows(NULL,row,4); }
static void car(void) { ui_event(NULL,CICFW_MOD_EV_DATA_UPDATE,231,car_parcel); }
static void wait_ms(long ms) { struct timespec t={ms/1000,ms%1000*1000000}; nanosleep(&t,NULL); }
/* From the BMW menu straight to the full screen; Back leaves the row; the next entry goes straight again. */
static void test_entry(void)
{
    char row[4][CICFW_ROW_MAX];
    int again;
    ui_event(NULL,CICFW_MOD_EV_DATA_UPDATE,238,known_language); /* autostart */
    car(); wait_ms(250); car();
    assert(!entered); /* nobody has opened the entry yet */
    for(again=1;again<=2;again++) {
        ui_event(NULL,CICFW_MOD_EV_DATA_UPDATE,238,known_language);
        assert(ui_rows(NULL,row,4)==1 && !strcmp(row[0],"Open xDrive"));
        car();
        assert(entered==again-1); /* the CIC is still opening the page */
        wait_ms(250); car(); car();
        assert(entered==again && ui_shown);
        ui_event(NULL,CICFW_MOD_EV_VISIBILITY,0,NULL); /* Back */
        ui_event(NULL,CICFW_MOD_EV_FOCUS,1,NULL);
        assert(ui_rows(NULL,row,4)==1);
        wait_ms(250); car(); ui_rows(NULL,row,4); wait_ms(250); car();
        assert(entered==again && !ui_shown); /* repaints and data do not bring it back */
        ui_event(NULL,CICFW_MOD_EV_DATA_UPDATE,238,car_parcel); /* the CIC changes language */
        ui_rows(NULL,row,4); wait_ms(250); car();
        assert(entered==again);
    }
    ui_choose(NULL,0);
    assert(entered==3 && ui_shown);
    ui_event(NULL,CICFW_MOD_EV_VISIBILITY,0,NULL);
    ui_event(NULL,CICFW_MOD_EV_FOCUS,1,NULL);
    ui_event(NULL,CICFW_MOD_EV_DATA_UPDATE,238,known_language);
    ui_rows(NULL,row,4);
    wait_ms(3100); car();
    assert(entered==3); /* too late: the user may be elsewhere */
    ui_failed=1; /* no renderer: the BMW list, no attempts */
    ui_event(NULL,CICFW_MOD_EV_DATA_UPDATE,238,known_language);
    assert(ui_rows(NULL,row,4)>1);
    wait_ms(250); car();
    assert(entered==3);
    ui_failed=0;
}
/* Parked, no car data at all: the timer of the CIC opens it, but only while the entry is in front. */
static void test_turn(CicFwHostV1 *h)
{
    char row[4][CICFW_ROW_MAX];
    int before=entered;
    static int app;
    h->native_app=&app; h->refresh=refresh; hmi_post=post;
    ui_event(NULL,CICFW_MOD_EV_DATA_UPDATE,238,known_language);
    ui_rows(NULL,row,4); ui_rows(NULL,row,4);
    assert(posted && posted_ms==TURN_MS && entered==before);
    in_front=1; run_posted();
    assert(entered==before+1 && ui_shown && ui_focus==0 && !ui_turn);
    refresh(NULL); assert(entered==before+1);
    ui_event(NULL,CICFW_MOD_EV_VISIBILITY,0,NULL); /* Back: it stays closed */
    ui_event(NULL,CICFW_MOD_EV_FOCUS,1,NULL);
    ui_rows(NULL,row,4); assert(!posted && !ui_shown);
    ui_event(NULL,CICFW_MOD_EV_DATA_UPDATE,238,known_language); /* and opens again the next time */
    ui_rows(NULL,row,4);
    in_front=0; run_posted(); assert(entered==before+1 && !ui_shown); /* another menu came first */
    ui_event(NULL,CICFW_MOD_EV_FOCUS,1,NULL);
    ui_event(NULL,CICFW_MOD_EV_DATA_UPDATE,238,known_language);
    ui_rows(NULL,row,4); in_front=1; run_posted(); assert(entered==before+2 && ui_shown);
    ui_event(NULL,CICFW_MOD_EV_VISIBILITY,0,NULL);
    ui_event(NULL,CICFW_MOD_EV_FOCUS,1,NULL);
    in_front=0; h->refresh=NULL;
}
static void settled(void) { ui_page_at-=SETTLE_MS; }
static void key(unsigned code)
{
    CicFwKeyEventV1 k;
    memset(&k,0,sizeof k);
    k.struct_size=sizeof k; k.key=code; k.steps=1; k.pressed=1;
    ui_key(&k);
}
int main(void)
{
    CicFwHostV1 h={0};
    int i;
    h.log=quiet; h.request_leave_fullscreen=leave;
    h.enter_fullscreen=enter; h.parcel_bytes=bytes;
    h.struct_size=sizeof h; h.dir=".";
    h.capabilities=CICFW_HOST_CAP_KEY|CICFW_HOST_CAP_VISIBILITY;
    host=&h;
    ui_running=1; /* no renderer here */
    test_entry();
    test_turn(&h);
    busy=0; cic_lang=2;
    initialized=1; ui_shown=1; ui_focus=0;
    for(i=0;i<20;i++) key(CICFW_KEY_CCW);
    assert(ui_focus==TOGGLE); /* the state and the speed are part of the car */
    current.dsc_id=0xf1860; current.uds=1; current.lmv=1; ui_page_at=ui_now();
    key(CICFW_KEY_PUSH); assert(!check_off && !busy); /* the second push of a double one, in the menu */
    settled(); key(CICFW_KEY_PUSH); assert(check_off && busy);
    key(CICFW_KEY_PUSH); assert(!check_off); busy=again=waiting_for_zero=0; current.uds=0;
    for(i=0;i<20;i++) key(CICFW_KEY_CW);
    assert(ui_focus==LANGUAGE);
    for(i=1;i<=LANGS;i++) { key(CICFW_KEY_PUSH); assert(lang_choice==(unsigned)i%LANGS && (dirty&SAVE_LANGUAGE)); }
    current.fault_count=2; speed=0; speed_time=time(NULL);
    /* LMV_84: the question starts on Cancel; a double push does not confirm. */
    current.dsc_id=0xbca; current.transfer_id=0x1230; current.lmv=1; ui_focus=TOGGLE;
    key(CICFW_KEY_PUSH);
    assert(confirm_bench && ui_page==XD_CONFIRM && ui_focus==0 && row_style(XD_CONFIRM,4)==XD_DANGER);
    key(CICFW_KEY_PUSH);
    assert(!confirm_bench && !check_off && !bench_ok && ui_page==XD_MAIN);
    settled(); ui_focus=TOGGLE; key(CICFW_KEY_PUSH); assert(confirm_bench); key(CICFW_KEY_BACK);
    assert(!confirm_bench && !check_off && !left);
    /* Raised by the worker while the main page is open: the next push still cancels. */
    ui_focus=FAULTS; confirm_bench=1; key(CICFW_KEY_PUSH);
    assert(!confirm_bench && !bench_ok && !fault_page);
    settled(); ui_focus=TOGGLE; key(CICFW_KEY_PUSH); key(CICFW_KEY_CW); key(CICFW_KEY_PUSH);
    assert(!confirm_bench && bench_ok && check_off && busy);
    check_off=bench_ok=busy=again=0; current.dsc_id=current.transfer_id=0; ui_page=XD_MAIN; ui_focus=0;
    fault_page=1;
    key(CICFW_KEY_CW); key(CICFW_KEY_CW);
    assert(ui_page==XD_FAULT && ui_focus==2 && row_style(XD_FAULT,2)==XD_DANGER);
    key(CICFW_KEY_PUSH);
    assert(confirm_clear && ui_page==XD_CONFIRM && ui_focus==0);
    key(CICFW_KEY_PUSH); /* a second push cancels */
    assert(!confirm_clear && !clear_job);
    key(CICFW_KEY_CW); key(CICFW_KEY_CW); key(CICFW_KEY_PUSH);
    key(CICFW_KEY_CW);
    assert(ui_focus==4);
    key(CICFW_KEY_CCW);
    assert(ui_focus==0);
    key(CICFW_KEY_BACK);
    assert(!confirm_clear && fault_page && !clear_job);
    key(CICFW_KEY_CW); key(CICFW_KEY_CW); key(CICFW_KEY_PUSH);
    key(CICFW_KEY_CW); key(CICFW_KEY_PUSH);
    assert(clear_job && busy);
    result=CLEAR_NONE; busy=clear_job=0;
    key(CICFW_KEY_BACK);
    assert(!fault_page && !left && ui_focus==FAULTS); /* back on the row it came from */
    key(CICFW_KEY_BACK);
    assert(left==1);
    return 0;
}
