/* The controller on the full screen, without the renderer. POSIX only, like the full screen itself. */
#define XD_FULLSCREEN
#include "module.c"
#include <assert.h>
static int left;
void bd_moip_transport(BdTransport *t) { (void)t; }
static void quiet(void *ctx,const char *s) { (void)ctx; (void)s; }
static void leave(void *ctx) { (void)ctx; left++; }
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
    host=&h;
    initialized=1; ui_shown=1;
    for(i=0;i<20;i++) key(CICFW_KEY_CW);
    assert(ui_focus==LANGUAGE);
    for(i=1;i<=LANGS;i++) { key(CICFW_KEY_PUSH); assert(lang_choice==(unsigned)i%LANGS && (dirty&SAVE_LANGUAGE)); }
    current.fault_count=2; speed=0; speed_time=time(NULL);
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
    assert(!fault_page && !left);
    key(CICFW_KEY_BACK);
    assert(left==1);
    return 0;
}
