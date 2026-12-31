#include "scan.h"
#include "service.h"
#include <assert.h>

static int writes,fail,st,kwp,mode,releases;
static int stationary(void){ return fail!=1 || ++st==1; }
static int begin(void *ctx,int clear){(void)ctx;(void)clear;return 0;}
static void end(void *ctx){(void)ctx;}
static char last[200];
static void record(const char *msg){assert(msg && *msg);if(!strncmp(msg,"ECU=29 req=2E",13) || !strncmp(msg,"ECU=29 req=31",13))strcpy(last,msg);}
static int value;
static int query(void *ctx,unsigned addr,const unsigned char *q,unsigned len,
 unsigned char *r,unsigned *n,unsigned *nrc,unsigned ms){
    (void)ctx;(void)ms;
    memset(r,0,512);
    if(addr==0x19) {
        static const unsigned char open84[]={0x2e,0xf0,0x16,1,0xff,1,0x4e,0x10};
        static const unsigned char off84[]={0x2e,0xf0,0x16,0,0xff,0,0x4e,0x20};
        if(q[0]==0x1a){r[0]=0x5a;r[1]=0x80;r[10]=0x12;r[11]=0x30;*n=14;return 0;}
        if(q[0]==0x2e){
            assert(len==8);
            if(!memcmp(q,off84,8)) { releases++;mode=0; }
            else {
                assert(!memcmp(q,open84,8));
                writes++;
                if(fail==2) {*nrc=0x22;memcpy(r,"\x7f\x2e\x22",3);*n=3;return 1;}
                mode=fail!=4;
                if(fail==3) return 2;
            }
            memcpy(r,"\x6e\xf0\x16",3);*n=3;return 0;
        }
        assert(len==3 && q[0]==0x22 && q[1]==0x40 && q[2]==0x12);
        if(fail==5) return 2;
        memcpy(r,"\x62\x40\x12\0\xff\0\x4e\x20\x4e\x20",10);
        if(mode) { r[3]=r[5]=1;r[7]=0x10; }
        *n=10;return 0;
    }
    if(q[0]==0x1a){r[0]=0x5a;r[1]=0x80;r[10]=11;r[11]=0xc1;*n=14;return 0;}
    if(q[0]==0x31){
        assert(len==3 && q[1]==0x20 && q[2]<=1 && kwp);
        writes++;
        if(fail==2) {*nrc=0x22;r[0]=0x7f;r[1]=q[0];r[2]=0x22;*n=3;return 1;}
        memcpy(r,"\x71\x20",2);r[2]=fail==4?(q[2]^1):q[2];*n=3;return 0;
    }
    if(q[0]==0x22 && q[1]==0xf1){memcpy(r,"\x62\xf1\x50\x0f\x18\x60",6);*n=6;return 0;}
    if(q[0]==0x2e){
        assert(len==4 && q[1]==0xdb && q[2]==0xe1 && q[3]<=1);
        writes++;
        if(fail==2) {*nrc=0x22;r[0]=0x7f;r[1]=q[0];r[2]=0x22;*n=3;return 1;}
        if(fail==3) return 2;
        if(fail!=5) value=q[3];
        memcpy(r,"\x6e\xdb\xe1",3);*n=3;return 0;
    }
    assert(q[0]==0x22 && q[1]==0xdb && q[2]==0xe1);
    if(fail==4) return 2;
    memcpy(r,"\x62\xdb\xe1",3);r[3]=value;*n=4;return 0;
}
int main(void){
    (void)scan;(void)service_clear;
    BdTransport t={begin,query,end,NULL,NULL,NULL};
    Snapshot s={0};
    enum LmvResult expected[]={LMV_OK,LMV_STOPPED,LMV_REJECTED,LMV_FAILED,LMV_UNVERIFIED,LMV_UNVERIFIED};
    int now;
    assert(lmv_dsc(0xf1620) && lmv_dsc(0xf2850) && !lmv_dsc(0xf1480) && !lmv_dsc(0xbca));
    assert(lmv_dsc(0xf1060));
    s.uds=1;s.dsc_id=0xf1860;
    for(fail=0;fail<6;fail++){
        writes=st=0;value=s.lmv=1;
        assert(lmv_write(&t,record,&s,0,stationary,&now)==expected[fail]);
        assert(writes==(fail!=1));
        assert(now==(fail==0?0:1));
        if(fail==0) assert(!strcmp(last,"ECU=29 req=2EDBE100 rc=0 nrc=00 len=3 data=6EDBE1"));
        if(fail==2) assert(!strcmp(last,"ECU=29 req=2EDBE100 rc=1 nrc=22 len=3 data=7F2E22"));
        if(fail==3) assert(!strcmp(last,"ECU=29 req=2EDBE100 rc=2 nrc=00 len=0 data="));
    }
    fail=0;writes=0;s.lmv=0;value=0;
    assert(lmv_write(&t,record,&s,0,stationary,&now)==LMV_SAME && !writes);
    assert(lmv_write(&t,record,&s,1,stationary,&now)==LMV_OK && writes==1 && now==1);
    s.lmv=-1;
    assert(lmv_write(&t,record,&s,0,stationary,&now)==LMV_UNSUPPORTED);
    s.lmv=1;s.uds=0;
    assert(lmv_write(&t,record,&s,0,stationary,&now)==LMV_UNSUPPORTED);
    s.uds=1;s.dsc_id=0xbc1;s.transfer_id=0;
    assert(lmv_write(&t,record,&s,0,stationary,&now)==LMV_UNSUPPORTED && writes==1);
    memset(&s,0,sizeof s);
    s.dsc_id=0xbc1;s.transfer_id=0x950;kwp=1;
    assert(dxc_supported(&s));
    for(fail=0;fail<5;fail++){
        enum LmvResult ex[]={LMV_OK,LMV_STOPPED,LMV_REJECTED,LMV_OK,LMV_UNVERIFIED};
        writes=st=0;
        assert(dxc_write(&t,record,&s,0,stationary,&now)==ex[fail]);
        assert(writes==(fail!=1));
        if(fail==2) assert(!strcmp(last,"ECU=29 req=312001 rc=1 nrc=22 len=3 data=7F3122"));
    }
    fail=0;writes=0;
    assert(dxc_write(&t,record,&s,1,stationary,&now)==LMV_OK && now==1 && writes==1);
    s.dsc_id=0xbc2;assert(dxc_supported(&s) && switchable(&s) && auto_allowed(&s));     /* E60 */
    s.transfer_id=0;assert(!dxc_supported(&s) && !switchable(&s));                      /* only with a transfer case */
    s.dsc_id=0xbc1;
    assert(dxc_write(&t,record,&s,0,stationary,&now)==LMV_UNSUPPORTED);
    s.transfer_id=0x950;s.dsc_id=0xbc6;
    assert(dxc_write(&t,record,&s,0,stationary,&now)==LMV_UNSUPPORTED && writes==1);
    /* LMV_84: own job on 0x19; a result that cannot be read back is released. */
    s.dsc_id=0xbca;s.transfer_id=0x1230;
    assert(!dxc_supported(&s) && bench_supported(&s) && switchable(&s) && !auto_allowed(&s));
    for(fail=0;fail<6;fail++){
        enum LmvResult ex[]={LMV_OK,LMV_STOPPED,LMV_REJECTED,LMV_OK,LMV_UNVERIFIED,LMV_UNVERIFIED};
        writes=st=mode=releases=0;s.lmv=1;
        assert(bench_write(&t,record,&s,0,stationary,&now)==ex[fail]);
        assert(writes==(fail!=1) && releases==(fail>3));
        assert(now==(fail==0||fail==3?0:fail==5?-1:1));
        if(fail==2) assert(last_nrc==0x22);
    }
    fail=0;s.lmv=0;mode=1;releases=0;
    assert(bench_write(&t,record,&s,1,stationary,&now)==LMV_OK && now==1 && releases==1 && !mode);
    s.transfer_id=0x950;
    assert(bench_write(&t,record,&s,0,stationary,&now)==LMV_UNSUPPORTED);
    s.uds=1;s.dsc_id=0xf1060;s.transfer_id=0xf1480;s.lmv=-1;
    assert(switchable(&s) && auto_allowed(&s));
    s.dsc_id=0xf9999;                   /* not listed: its own answer decides */
    assert(!switchable(&s) && !auto_allowed(&s));
    s.lmv=1;
    assert(switchable(&s) && auto_allowed(&s));
    s.transfer_id=0;
    assert(!switchable(&s));
    return 0;
}
