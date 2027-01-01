/* Draws the real rows of the module, with sample data, on every page and in every language at 1280 and
 * 800 px. Fails if a text is cut off. With a folder as argument it saves the screens there. */
#include "module.c"
#include "look.h"
#include "screen_draw.h"
#include <assert.h>
void xd_link(BdTransport *t,void (*log)(const char *),int (*go)(void),const volatile int *c) { (void)t;(void)log;(void)go;(void)c; }
void xd_link_own(int on) { (void)on; }
static void quiet(void *ctx,const char *s) { (void)ctx; (void)s; }
static const char *folder;
static int bad,wide;
static void shot(const char *name,int page,int focus)
{
    static char text[XD_ROWS][CICFW_ROW_MAX];
    char path[600];
    XdMsg m;
    int i,n=rows(NULL,text,XD_ROWS),letters=lang_now()>LANG_IT?XD_LETTERS:0;
    memset(&m,0,sizeof m);
    m.kind=XD_TITLE; m.page=page; m.style=letters;
    snprintf(m.text,sizeof m.text,"%s",page_title(page));
    draw_message(&m);
    if(page==XD_MAIN) for(i=0;i<XD_CAR_TEXTS;i++) { car_message(i,&m); m.style=letters; draw_message(&m); }
    for(i=0;i<n;i++) {
        size_t len=strlen(text[i]);
        if(len>=CICFW_ROW_MAX-1) { printf("FAIL too long for a row: %s\n",text[i]); bad=1; }
        memset(&m,0,sizeof m);
        m.kind=XD_ROW; m.index=i; m.count=n; m.focus=focus; m.page=page; m.style=row_style(page,i)|letters;
        snprintf(m.text,sizeof m.text,"%s",text[i]);
        draw_message(&m);
    }
    /* The BMW list: Polish without its letters; Russian only on a CIC in Russian. */
    n=rows_for(1,text,XD_ROWS);
    for(i=0;i<n;i++) {
        const char *p;
        if(lang_choice==LANG_RU && strstr(text[i],"\xd0")) { printf("FAIL Russian in the BMW list: %s\n",text[i]); bad=1; }
        for(p=text[i];lang_choice==LANG_PL && *p;p++) if((unsigned char)*p==0xc4 || (unsigned char)*p==0xc5) { printf("FAIL letters in the BMW list: %s\n",text[i]); bad=1; }
    }
    snprintf(path,sizeof path,"%s/%s-%d-%u.ppm",folder?folder:"",name,wide,lang_choice);
    bad|=draw_now(folder?path:NULL);
}
static void vtg(unsigned long id)
{
    static const double sample[FIELD_COUNT]={2.4,112.5,61,18,74,12,250,245,88.4,1840,14.2,14.1,32,1,3,0,0,0,1,1};
    int i;
    current.transfer_id=id;
    for(i=0;i<FIELD_COUNT;i++) put_value(&current.vtg,i,sample[i]);
}
int main(int argc,char **argv)
{
    static CicFwHostV1 h;
    int size,i;
    h.log=quiet;
    host=&h;
    if(argc>1) folder=argv[1];
    initialized=1;
    /* Controllers that cannot be switched: the two rows do nothing, but a startup request can be taken back. */
    current.dsc_id=0xf9999; current.uds=1; current.lmv=-1;
    choose(NULL,TOGGLE); assert(!check_off && !check_on && !busy);
    choose(NULL,AUTO); assert(!automatic && !check_off && !busy);
    automatic=check_off=1; choose(NULL,AUTO); assert(!automatic);
    check_off=busy=dirty=again=0; current.dsc_id=0xf1860; current.lmv=1;
    choose(NULL,TOGGLE); assert(check_off && busy);
    check_off=busy=waiting_for_zero=again=0;
    for(size=0;size<2;size++) {
        wide=size?800:1280;
        draw_size(wide);
        for(lang_choice=LANG_AUTO;lang_choice<LANGS;lang_choice++) {
            memset(&current,0,sizeof current);
            speed=0; speed_time=time(NULL);
            busy=details=fault_page=confirm_clear=confirm_bench=check_off=0; notice=LMV_NONE;
            result=CLEAR_NONE;
            current.dsc_id=0xbca; current.transfer_id=0x950; current.lmv=1; current.fault_count=0; current.vtg.faults=0; current.clutch=2;
            put_value(&current.vtg,ACTUAL,245); shot("main",XD_MAIN,2);
            current.clutch=current.lmv=-1; busy=1; shot("reading",XD_MAIN,2); busy=0; forced=1; notice=LMV_UNVERIFIED; shot("unknown",XD_MAIN,2);
            forced=0; notice=LMV_NONE; current.clutch=0x35; shot("clutch",XD_MAIN,2); current.clutch=2; current.lmv=1;
            shot("language",XD_MAIN,LANGUAGE);
            current.uds=1; current.dsc_id=0xf9999; current.transfer_id=0; current.lmv=-1; current.vtg.valid=0; current.clutch=-1; shot("no-switch",XD_MAIN,2);
            current.clutch=2; put_value(&current.vtg,ACTUAL,180);
            current.uds=0; current.dsc_id=0xbca; current.lmv=1; current.transfer_id=0x950;
            check_off=1; speed=423; shot("cancel",XD_MAIN,2); check_off=0; speed=0;
            last_nrc=0x22;
            for(i=LMV_STOPPED;i<=LMV_BUSY;i++) { if(i==LMV_UNSUPPORTED) continue; notice=i; shot(i==LMV_REJECTED?"rejected":i==LMV_BUSY?"busy":"notice",XD_MAIN,2); }
            notice=LMV_NONE; current.transfer_id=0x1230;
            shot("main-lmv84",XD_MAIN,2);
            confirm_bench=1; shot("bench",XD_CONFIRM,0);
            { unsigned long dsc=current.dsc_id; current.dsc_id=0xbc5; current.bench_refused=1; shot("bench-dsc",XD_CONFIRM,0);
              current.dsc_id=dsc; current.bench_refused=0; }
            confirm_bench=0; current.transfer_id=0x950;
            current.lmv=0; check_off=automatic=save_error=1; speed=420;
            current.lmv=1; shot("waiting",XD_MAIN,2); current.lmv=0; put_value(&current.vtg,ACTUAL,0);
            save_error=0; automatic=check_off=0; speed=0; shot("disabled",XD_MAIN,2);
            check_off=automatic=save_error=0; speed=0; current.vtg.valid=0;
            current.fault_count=14;
            for(i=0;i<14;i++) { current.faults[i].code=0x5dc0+i*3; current.faults[i].status=i%3?0x24:0x28; }
            fault_page=1;
            shot("faults",XD_FAULT,1);
            shot("faults-end",XD_FAULT,16);
            busy=1; shot("faults-busy",XD_FAULT,1); busy=0;
            speed=200; shot("faults-moving",XD_FAULT,2); speed=0;
            for(i=CLEAR_WORKING;i<=CLEAR_NO_REPORT;i++) { result=i; if(i==CLEAR_DONE) current.fault_count=0; shot(i==CLEAR_DONE?"faults-cleared":"faults-result",XD_FAULT,1); current.fault_count=14; }
            result=CLEAR_NONE;
            confirm_clear=1; shot("confirm",XD_CONFIRM,0); confirm_clear=fault_page=0;
            details=1;
            vtg(0x950); shot("vtg",XD_VTG,1); shot("vtg-end",XD_VTG,18);
            for(i=0;i<8;i++) { current.clutch=i*16+i; shot("vtg-clutch",XD_VTG,2); }
            current.clutch=2; vtg(0x1230); shot("vtg-e84",XD_VTG,1);
            current.vtg.stored=2; current.vtg.faults=2; current.vtg.codes[0].code=0x55c4; current.vtg.codes[1].code=0x55c5;
            vtg(0xf1480); shot("vtg-f",XD_VTG,2); shot("vtg-f-end",XD_VTG,20);
            memset(&current.vtg,0,sizeof current.vtg);
            current.vtg.faults=-1; busy=1; shot("vtg-empty",XD_VTG,2);
        }
    }
    return bad;
}
