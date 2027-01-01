/* See link.h. Worker thread only. */
#include "link.h"
#include "cicfw/diagc.h"
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#ifndef WAIT_MS
#define WAIT_MS 40000u /* a cfwdiagd that knows no hold keeps an unused connection for 15 s, and a try may take 8 */
#endif
#define PAUSE_MS 500u

static BdTransport own;
static CicFwDiagClient shared;
static CicFwDiagReply reply;
static int own_wanted,own_open;
static char text[400];
static void (*say)(const char *);
static int (*again)(void);

static void copy_text(void)
{
    unsigned n=reply.size<sizeof text?reply.size:(unsigned)sizeof text-1;
    memcpy(text,reply.bytes,n);
    text[n]=0;
}

static int open_own(int wait)
{
    cicfw_u32 start=cicfw_clock_ms();
    char line[480];
    int rc,tries=0;
    for(;;) {
        /* Our own readings left cfwdiagd with a connection: it gives that one back until hang_up(). Before every try,
         * because another app may have started it meanwhile. Without the service, or with an older one, just wait. */
        if(cicfw_diagc_hold(&shared,120000u,&reply)) cicfw_diagc_close(&shared);
        rc=own.open(own.ctx,1);
        snprintf(text,sizeof text,"%s",own.status?own.status(own.ctx):"");
        ++tries;
        if(!rc) { own_open=1; break; }
        snprintf(line,sizeof line,"Own connection refused, try %d, open=%d: %s",tries,rc,text);
        say(line);
        /* -2: the CIC says that the car network is off. Waiting does not help. */
        if(rc==-2 || !wait || !again() || cicfw_clock_ms()-start>=WAIT_MS) break;
        usleep(PAUSE_MS*1000u);
        if(!again()) break;
    }
    if(!rc && tries>1) say("Own connection open");
    if(rc) cicfw_diagc_close(&shared);
    return rc;
}

static void hang_up(void)
{
    if(own_open) own.close(own.ctx);
    own_open=0;
    cicfw_diagc_close(&shared);
}

/* During a change the own connection stays: closed between two steps, another app could take it. */
static void l_close(void *ctx)
{
    (void)ctx;
    if(!own_wanted) hang_up();
}

static int l_open(void *ctx,int writes)
{
    (void)ctx;
    if(own_open && own_wanted) { text[0]=0; return 0; }
    hang_up();
    text[0]=0;
    if(writes || own_wanted) return open_own(1);
    if(!cicfw_diagc_ready(&shared,&reply)) { copy_text(); return 0; }
    copy_text();
    if(reply.nrc>CICFW_DIAGC_OPEN) return -(int)(reply.nrc-CICFW_DIAGC_OPEN);
    if(reply.nrc) return -1;
    cicfw_diagc_close(&shared);
    if(shared.cancel && *shared.cancel) return -1;
    say("Shared diagnosis not reachable, using an own connection");
    return open_own(0);
}

static int l_query(void *ctx,unsigned target,const unsigned char *req,unsigned n,
                   unsigned char *resp,unsigned *rn,unsigned *nrc,unsigned timeout_ms)
{
    CicFwDiagStep step;
    int rc,tries=0;
    (void)ctx;
    text[0]=0;
    if(own_open) {
        rc=own.query(own.ctx,target,req,n,resp,rn,nrc,timeout_ms);
        if(rc<0) snprintf(text,sizeof text,"%s",own.status?own.status(own.ctx):"");
        return rc;
    }
    *nrc=0;
    /* Only readings here: a clear is a change as well. */
    if(!cicfw_diag_allowed(req,n)) { snprintf(text,sizeof text,"not on the shared connection"); return -1; }
    step.bytes=req;
    step.size=n;
    do rc=cicfw_diagc_query(&shared,target,&step,1,0,timeout_ms,&reply);
    while(rc<0 && reply.nrc==CICFW_DIAGC_LOST && !tries++);
    if(rc<0) { copy_text(); return -1; }
    if(rc==2) return 2;
    *nrc=reply.nrc;
    *rn=reply.size;
    memcpy(resp,reply.bytes,reply.size);
    return rc;
}

static const char *l_status(void *ctx) { (void)ctx; return text; }

void xd_link_own(int on)
{
    own_wanted=on;
    if(!on) hang_up();
}

void xd_link(BdTransport *t,void (*log)(const char *),int (*keep_trying)(void),const volatile int *closing)
{
    memset(t,0,sizeof *t);
    bd_moip_transport(&own);
    cicfw_diagc_init(&shared);
    shared.cancel=closing;
    shared.limit_ms=30000u;
    own_wanted=own_open=0;
    say=log;
    again=keep_trying;
    t->open=l_open; t->query=l_query; t->close=l_close; t->status=l_status;
}
