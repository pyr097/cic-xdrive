/* The send filter of the bundled MOIP transport against the writes of service.h.
 * The other tests replace the transport, so they pass even if no write can leave the CIC. */
#include "moip.c"
#include "scan.h"
#include "service.h"
#include <assert.h>

static int sent,mode,state=1;
static int stationary(void){return 1;}
static int begin(void *ctx,int clear){(void)ctx;(void)clear;return 0;}
static void end(void *ctx){(void)ctx;}
static void record(const char *s){(void)s;}
/* Answers like the ECUs, but only to what the real filter lets out. */
static int query(void *ctx,unsigned addr,const unsigned char *q,unsigned len,
 unsigned char *r,unsigned *n,unsigned *nrc,unsigned ms)
{
    (void)ctx;(void)nrc;(void)ms;
    if(!send_ok(addr,q,len)) return -1;
    memset(r,0,512);
    if(q[0]==0x1a) {
        r[0]=0x5a;r[1]=0x80;
        r[10]=addr==0x29?0x0b:0x12;r[11]=addr==0x29?0xc1:0x30;
        *n=14;return 0;
    }
    if(q[0]==0x22 && q[1]==0xf1) { memcpy(r,"\x62\xf1\x50\x0f\x10\x60",6);*n=6;return 0; }
    if(q[0]==0x22 && q[1]==0xdb) { memcpy(r,"\x62\xdb\xe1",3);r[3]=(unsigned char)state;*n=4;return 0; }
    if(q[0]==0x22) {
        memcpy(r,"\x62\x40\x12\0\xff\0\x4e\x20\x4e\x20",10);
        if(mode) { r[3]=r[5]=1;r[7]=0x10; }
        *n=10;return 0;
    }
    sent++;
    if(q[0]==0x31) { memcpy(r,"\x71\x20",2);r[2]=q[2]; }
    else {
        memcpy(r,q,3);r[0]=0x6e;
        if(addr==0x19) mode=q[3]; else state=q[3];
    }
    *n=3;return 0;
}

int main(void)
{
    static const struct { unsigned target,n; unsigned char q[9]; } no[]={
        {0x29,4,{0x2e,0xdb,0xe1,2}},              /* other value */
        {0x29,4,{0x2e,0xdb,0xe2,0}},              /* other identifier */
        {0x29,5,{0x2e,0xdb,0xe1,0,0}},            /* longer */
        {0x29,3,{0x2e,0xdb,0xe1}},
        {0x29,3,{0x31,0x20,2}},
        {0x29,3,{0x31,0x21,1}},
        {0x29,4,{0x31,0x20,1,0}},
        {0x19,4,{0x2e,0xdb,0xe1,0}},              /* right bytes, other ECU */
        {0x19,3,{0x31,0x20,1}},
        {0x12,3,{0x31,0x20,1}},
        {0x29,8,{0x2e,0xf0,0x16,1,0xff,1,0x4e,0x10}},
        {0x19,8,{0x2e,0xf0,0x16,1,0xff,1,0x4e,0x20}}, /* bench mode with another torque */
        {0x19,8,{0x2e,0xf0,0x16,1,0,1,0x4e,0x10}},
        {0x29,2,{0x10,0x03}},{0x29,2,{0x11,0x01}},{0x29,2,{0x27,0x01}},
    };
    BdTransport t={begin,query,end,NULL,NULL,NULL};
    Snapshot s;
    unsigned i;
    int now;
    (void)scan;(void)service_clear;(void)auto_allowed;(void)switchable;
    memset(&s,0,sizeof s);
    s.uds=1;s.dsc_id=0xf1060;s.transfer_id=0xf1480;s.lmv=1;
    assert(lmv_write(&t,record,&s,0,stationary,&now)==LMV_OK && now==0);
    s.lmv=0;
    assert(lmv_write(&t,record,&s,1,stationary,&now)==LMV_OK && now==1 && sent==2);
    memset(&s,0,sizeof s);
    s.dsc_id=0xbc1;s.transfer_id=0x950;
    assert(dxc_write(&t,record,&s,0,stationary,&now)==LMV_OK && now==0);
    assert(dxc_write(&t,record,&s,1,stationary,&now)==LMV_OK && now==1 && sent==4);
    s.transfer_id=0x1230;s.lmv=1;
    assert(bench_write(&t,record,&s,0,stationary,&now)==LMV_OK && now==0);
    s.lmv=0;
    assert(bench_write(&t,record,&s,1,stationary,&now)==LMV_OK && now==1 && sent==6);
    for(i=0;i<sizeof no/sizeof *no;i++) assert(!send_ok(no[i].target,no[i].q,no[i].n));
    assert(send_ok(0x29,BD_REQ_KWP_CLEAR,3) && send_ok(0x29,BD_REQ_UDS_CLEAR,4));
    return 0;
}
