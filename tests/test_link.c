/* Which connection a request takes, and how the own one waits its turn. */
#define WAIT_MS 1500u
#include "link.c"
#include <assert.h>
static int ready_rc,ready_nrc,own_fail,own_opens,own_queries,shared_queries,cancel,logs,lose;
static cicfw_u32 fake_ms;
cicfw_u32 cicfw_clock_ms(void) { return fake_ms; }
int cicfw_diag_allowed(const unsigned char *r,unsigned n) { (void)n; return r[0]==0x22; }
void cicfw_diagc_init(CicFwDiagClient *c) { memset(c,0,sizeof *c); c->sock=-1; }
static int held,no_hold;
void cicfw_diagc_close(CicFwDiagClient *c) { c->sock=-1; held=0; }
static int holds;
int cicfw_diagc_hold(CicFwDiagClient *c,unsigned ms,CicFwDiagReply *r)
{
    memset(r,0,sizeof *r); assert(ms); holds++;
    if(no_hold) return -1;
    c->sock=5; held=1;
    return 0;
}
int cicfw_diagc_ready(CicFwDiagClient *c,CicFwDiagReply *r)
{
    (void)c; memset(r,0,sizeof *r); r->nrc=(unsigned)ready_nrc; memcpy(r->bytes,"note",4); r->size=4;
    return ready_rc;
}
int cicfw_diagc_query(CicFwDiagClient *c,unsigned target,const CicFwDiagStep *s,unsigned count,unsigned age,unsigned ms,CicFwDiagReply *r)
{
    (void)c;(void)ms; assert(target==0x29 && count==1 && !age);
    shared_queries++; memset(r,0,sizeof *r);
    if(lose) { lose--; r->nrc=CICFW_DIAGC_LOST; return -1; }
    r->size=4; memcpy(r->bytes,"\x62",1); memcpy(r->bytes+1,s->bytes+1,2); r->bytes[3]=1;
    return 0;
}
static int o_open(void *x,int clear) { (void)x;(void)clear; own_opens++; assert(held!=no_hold); fake_ms+=100; return own_fail && own_fail-->0?-3:0; }
static int o_query(void *x,unsigned t,const unsigned char *q,unsigned n,unsigned char *r,unsigned *rn,unsigned *nrc,unsigned ms)
{ (void)x;(void)t;(void)q;(void)n;(void)r;(void)rn;(void)nrc;(void)ms; own_queries++; return 0; }
static int own_closes;
static void o_close(void *x) { (void)x; own_closes++; }
static const char *o_status(void *x) { (void)x; return "busy"; }
void bd_moip_transport(BdTransport *t) { memset(t,0,sizeof *t); t->open=o_open; t->query=o_query; t->close=o_close; t->status=o_status; }
static void logger(const char *s) { (void)s; logs++; }
static int go(void) { fake_ms+=100; return !cancel; }
int main(void)
{
    static const unsigned char read[]={0x22,0xdb,0xe1},write[]={0x2e,0xdb,0xe1,0},clear[]={0x14,0xff,0xff,0xff};
    unsigned char r[512]; unsigned n=0,nrc=0; const volatile int closing=0; BdTransport t;
    xd_link(&t,logger,go,&closing);
    /* readings: shared, and never a change on it */
    assert(!t.open(NULL,0) && !own_opens && !strcmp(t.status(NULL),"note"));
    assert(!t.query(NULL,0x29,read,3,r,&n,&nrc,100) && n==4 && r[3]==1 && !own_queries);
    assert(t.query(NULL,0x29,write,4,r,&n,&nrc,100)==-1 && t.query(NULL,0x29,clear,4,r,&n,&nrc,100)==-1);
    assert(shared_queries==1);
    lose=1; assert(!t.query(NULL,0x29,read,3,r,&n,&nrc,100) && shared_queries==3);
    lose=5; assert(t.query(NULL,0x29,read,3,r,&n,&nrc,100)==-1 && shared_queries==5); lose=0;
    /* a taken service is told as such, without a try of our own */
    ready_rc=-1; ready_nrc=CICFW_DIAGC_OPEN+3; assert(t.open(NULL,0)==-3 && !own_opens);
    ready_nrc=CICFW_DIAGC_OPEN+2; assert(t.open(NULL,0)==-2 && !own_opens);
    /* no cfwdiagd: as before it existed */
    ready_nrc=0; assert(!t.open(NULL,0) && own_opens==1);
    ready_rc=0;
    /* a change: own connection, after waiting */
    own_opens=0; own_fail=2; assert(!t.open(NULL,1) && own_opens==3);
    assert(!t.query(NULL,0x29,write,4,r,&n,&nrc,100) && own_queries==1);
    t.close(NULL);
    assert(t.query(NULL,0x29,write,4,r,&n,&nrc,100)==-1 && own_queries==1);
    own_opens=0; own_fail=99; assert(t.open(NULL,1)==-3 && own_opens>2 && own_opens<9);
    own_opens=0; cancel=1; assert(t.open(NULL,1)==-3 && own_opens==1); cancel=own_fail=0;
    xd_link_own(1); own_opens=own_closes=0; assert(!t.open(NULL,0) && own_opens==1);
    t.close(NULL); assert(!own_closes && !t.open(NULL,1) && own_opens==1);   /* kept for the whole change */
    assert(held);                                   /* cfwdiagd opens none meanwhile */
    xd_link_own(0); assert(own_closes==1 && !own_open && !held);
    own_fail=1; cancel=1; assert(t.open(NULL,1)==-3 && !held); cancel=own_fail=0;
    no_hold=1; own_opens=holds=0; own_fail=1; assert(!t.open(NULL,1) && own_opens==2 && holds==2); t.close(NULL); /* older CFW */
    return 0;
}
