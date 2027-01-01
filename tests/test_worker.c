/* The real worker against a simulated E84: disable, torque before/after and the live page. */
#include "module.c"
#include <assert.h>

static char text[65536];
static pthread_mutex_t text_lock=PTHREAD_MUTEX_INITIALIZER;
static int passive,writes,torque=0x0a00;

static void capture(void *ctx,const char *s)
{
    (void)ctx;
    pthread_mutex_lock(&text_lock);
    if(strlen(text)+strlen(s)+2<sizeof text) { strcat(text,s); strcat(text,"\n"); }
    pthread_mutex_unlock(&text_lock);
}
static int has(const char *s)
{
    int found;
    pthread_mutex_lock(&text_lock);
    found=strstr(text,s)!=NULL;
    pthread_mutex_unlock(&text_lock);
    return found;
}
static volatile int taken;          /* another app has the diagnosis service */
static volatile int connecting;     /* 1 = the own connection takes its time and then opens, 2 = it is at it */
static int opened_own,own_mode;
static int (*go_on)(void);
static int begin(void *ctx,int own)
{
    struct timespec tick={0,20000000};
    (void)ctx;
    opened_own=own || own_mode;
    if(connecting && opened_own) for(connecting=2;connecting;) nanosleep(&tick,NULL);
    while(taken) { if(!opened_own || !go_on()) return -3; nanosleep(&tick,NULL); }
    return 0;
}
static void end(void *ctx){(void)ctx;}
static int query(void *ctx,unsigned addr,const unsigned char *q,unsigned len,
 unsigned char *r,unsigned *n,unsigned *nrc,unsigned ms)
{
    int value;
    (void)ctx;(void)nrc;(void)ms;
    memset(r,0,512);
    if(q[0]==0x1a) {
        r[0]=0x5a;r[1]=0x80;
        r[10]=addr==0x29?0x0b:0x12;r[11]=addr==0x29?0xca:0x30;
        *n=31;
        return 0;
    }
    if(q[0]==0x18) { memcpy(r,"\x58\0",2);*n=2;return 0; }
    assert(q[0]!=0x31);                 /* the DSC job does nothing on this car */
    if(q[0]==0x2e) {
        assert(opened_own);             /* a change never goes over the shared connection */
        assert(addr==0x19 && len==8 && q[1]==0xf0 && q[2]==0x16);
        writes++;
        passive=q[3];
        memcpy(r,"\x6e\xf0\x16",3);*n=3;
        return 0;
    }
    if(q[0]==0x22 && q[2]==0x12) {
        memcpy(r,"\x62\x40\x12\0\xff\0\x4e\x20\x4e\x20",10);
        if(passive) { r[3]=r[5]=1;r[7]=0x10; }
        *n=10;
        return 0;
    }
    if(q[0]==0x22 && q[1]==0x40 && (q[2]==0 || q[2]==0x0b)) { /* 14.25 V, 14 V; 1.5 A, 90 degrees */
        memset(r,0,23);memcpy(r,q,3);r[0]=0x62;
        if(!q[2]) { memcpy(r+3,"\x1c\x80\x1c\0",4); *n=7; }
        else { memcpy(r+9,"\x03\0",2); memcpy(r+15,"\x16\x80",2); *n=23; }
        return 0;
    }
    assert(addr==0x19 && q[0]==0x22 && q[1]==0x40 && q[2]>=2 && q[2]<=4);
    memcpy(r,q,3);r[0]=0x62;*n=5;
    value=q[2]==4?0x0200:passive?0:torque;
    r[3]=value>>8;r[4]=value&255;
    return 0;
}
void xd_link_own(int on) { own_mode=on; }
void xd_link(BdTransport *t,void (*log)(const char *),int (*go)(void),const volatile int *c)
{
    (void)log;(void)c;
    go_on=go;
    memset(t,0,sizeof *t);
    t->open=begin;t->query=query;t->close=end;
}
static int sample(void *ctx,const void *parcel,unsigned char *buf,unsigned cap)
{
    (void)ctx;
    assert(cap>=8);
    memcpy(buf,parcel,8);
    return 8;
}
/* Speed keeps arriving once per tick, as in the car. */
static int wait_for(const char *s,int kmh)
{
    unsigned char parcel[8]={0,0,0,0xe7,0,0,0,(unsigned char)kmh};
    struct timespec tick={0,100000000};
    int i;
    for(i=0;i<100;i++) {
        event(NULL,CICFW_MOD_EV_DATA_UPDATE,231,parcel);
        if(has(s)) return 1;
        nanosleep(&tick,NULL);
    }
    return 0;
}
static void forget(void)
{
    pthread_mutex_lock(&text_lock);
    text[0]=0;
    pthread_mutex_unlock(&text_lock);
}
/* One speed value of a parked car. */
static void standing(void)
{
    unsigned char parcel[8]={0,0,0,0xe7,0,0,0,0};
    event(NULL,CICFW_MOD_EV_DATA_UPDATE,231,parcel);
}
int main(void)
{
    CicFwHostV1 h={0};
    void *self;
    char list[32][CICFW_ROW_MAX];
    struct timespec pause={4,0};
    cic_lang=4;
    h.data_dir="xd-data";
    h.struct_size=sizeof h;
    h.abi_major=CICFW_MODULE_ABI_MAJOR;
    h.log=capture;
    h.parcel_bytes=sample;
    assert(!start(&h,&self));
    assert(wait_for("ECU=29 req=1802FFFF",0));
    choose(NULL,TOGGLE);
    assert(confirm_bench);
    choose(NULL,4);
    assert(wait_for("Torque after: VTG=1230 xDrive=off target=0 actual=0 clutch=02 speed=0",0));
    assert(has("Torque before: VTG=1230 xDrive=on target=100 actual=100 clutch=02 speed=0"));
    assert(writes==1 && passive==1);
    choose(NULL,VTG);
    assert(wait_for("Torque live: VTG=1230 xDrive=off target=0 actual=0 clutch=02 speed=6.0",60));
    assert(writes==1);
    assert(rows(NULL,list,32)>6);
    assert(!strcmp(list[2],"VTG: LMV_84 1230") && !strcmp(list[7],"Par real: 0 Nm") && strstr(list[8],": 1.5 A") && strstr(list[9],": 90.00") && !strcmp(list[10],"KL30: 14.25 V") && !strcmp(list[11],"KL30g: 14.00 V"));
    event(NULL,CICFW_MOD_EV_VISIBILITY,0,NULL);
    nanosleep(&(struct timespec){0,300000000},NULL);
    forget();
    nanosleep(&pause,NULL);
    assert(!has("Torque live"));
    event(NULL,CICFW_MOD_EV_VISIBILITY,1,NULL);
    assert(wait_for("Torque live",60));
    choose(NULL,0);
    forget();
    choose(NULL,TOGGLE);
    assert(wait_for("Torque after: VTG=1230 xDrive=on target=100 actual=100",0));
    assert(writes==2 && !passive);
    /* The service is taken: the readings stay, the screen says why, and the change waits its turn. */
    choose(NULL,VTG); choose(NULL,0);
    assert(wait_for("Torque after",0));
    forget();
    taken=1;
    choose(NULL,FAULTS);
    assert(wait_for("MOIP unavailable: no connection to the diagnosis service, open=-3",0));
    nanosleep(&(struct timespec){0,300000000},NULL);
    choose(NULL,0);
    pthread_mutex_lock(&state_lock);
    assert(current.dsc_id==0xbca && current.transfer_id==0x1230 && current.lmv==1 && notice==LMV_BUSY && !current.vtg.valid);
    assert(monitoring);
    good_time-=KEEP_SECONDS+1;
    pthread_mutex_unlock(&state_lock);
    forget();
    choose(NULL,FAULTS);
    assert(wait_for("MOIP unavailable",0));
    nanosleep(&(struct timespec){0,300000000},NULL);
    choose(NULL,0);
    pthread_mutex_lock(&state_lock);
    assert(!current.dsc_id && current.lmv<0);
    pthread_mutex_unlock(&state_lock);
    choose(NULL,TOGGLE);                /* nothing known: a disable, which waits */
    assert(has("Button: disable, xDrive=unknown speed=0"));
    nanosleep(&(struct timespec){0,300000000},NULL);
    assert(rows(NULL,list,32)==8 && !strcmp(list[7],"Diagn\xc3\xb3stico ocupado") && !strcmp(list[2],"Cancelar cambio"));
    assert(writes==2);
    choose(NULL,TOGGLE);
    assert(wait_for("Button: cancel",0) && !check_off);
    taken=0;
    nanosleep(&(struct timespec){0,300000000},NULL);
    forget();
    choose(NULL,FAULTS);
    assert(wait_for("ECU=29 req=1802FFFF",0));
    nanosleep(&(struct timespec){0,300000000},NULL);
    choose(NULL,0);
    pthread_mutex_lock(&state_lock);
    assert(current.lmv==1 && notice==LMV_NONE && !missed && writes==2);
    pthread_mutex_unlock(&state_lock);
    /* Cancelled while the connection opens: the command is not sent, however it ends. */
    passive=1;                          /* the switch reads off, so that an enable needs no question */
    choose(NULL,FAULTS); nanosleep(&pause,NULL); choose(NULL,0);
    pthread_mutex_lock(&state_lock); assert(current.lmv==0 && !busy); pthread_mutex_unlock(&state_lock);
    forget();
    connecting=1;
    standing();
    choose(NULL,TOGGLE);
    assert(has("Button: enable, xDrive=off speed=0 (" VERSION ")"));
    while(connecting!=2) nanosleep(&(struct timespec){0,20000000},NULL);
    choose(NULL,TOGGLE);
    assert(has("Button: cancel") && !check_on);
    connecting=0;
    assert(wait_for("xDrive write not sent: cancelled",0));
    nanosleep(&(struct timespec){0,300000000},NULL);
    assert(writes==2 && passive==1 && !check_on && !check_off);
    choose(NULL,LANGUAGE);
    stop(self); /* a change is saved even when leaving at once */
    assert(load_language()==LANG_EN);
    assert(!start(&h,&self));
    forget();
    assert(wait_for("ECU=29 req=1802FFFF",0));
    pthread_mutex_lock(&state_lock);
    assert(lang_choice==LANG_EN);
    pthread_mutex_unlock(&state_lock);
    stop(self);
    return 0;
}
