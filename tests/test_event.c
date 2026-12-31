#include "module.c"
#include <assert.h>
void xd_link(BdTransport *t,void (*log)(const char *),int (*go)(void),const volatile int *c) { (void)t;(void)log;(void)go;(void)c; }
void xd_link_own(int on) { (void)on; }
static int logs,refreshes;
static void capture(void *ctx,const char *s){ (void)ctx;assert(*s);logs++; }
static void refresh(void *ctx){(void)ctx;refreshes++;}
static int read_sample(void *ctx,const void *parcel,unsigned char *buf,unsigned cap){
    (void)ctx;
    assert(cap>=4);
    memcpy(buf,parcel,4);
    return 4;
}
/* The parcels of a real CIC: model id, then the value. */
static int real_len;
static int real_sample(void *ctx,const void *parcel,unsigned char *buf,unsigned cap){
    (void)ctx;
    assert(cap>=(unsigned)real_len);
    memcpy(buf,parcel,real_len);
    return real_len;
}
static void send(unsigned id,const void *data,int n){
    real_len=n;
    assert(event(NULL,2,id,data));
}
static void real_parcels(CicFwHostV1 *h){
    h->parcel_bytes=real_sample;
    initialized=1;
    speed=speedlock=-1;
    busy=0;
    check_off=waiting_for_zero=1;
    send(231,"\0\0\0\xe7\0\0\0\x32",8);
    assert(speed==50 && waiting_for_zero && !busy);
    send(231,"\0\0\0\xe7\0\0\5\x14",8);   /* 130.0 km/h */
    assert(speed==1300 && waiting_for_zero && !busy);
    send(231,"\0\0\0\xe7\0\0\xff\xff",8);
    assert(speed==-1);
    send(231,"\0\0\0\xe7\0\0\0\x01",8);
    assert(speed==1 && waiting_for_zero && !busy && !stopped(time(NULL)));
    send(231,"\0\0\0\xe8\0\0\0\0",8);
    assert(speed==-1 && !busy);
    send(231,"\0\0\0\xe7\x42\x48\0\0",8);
    assert(speed==-1 && !busy);
    send(233,"\0\0\0\xe9\1",5);
    send(231,"\0\0\0\xe7\0\0\0\0",8);
    assert(speed==0 && !stopped(time(NULL)) && waiting_for_zero && !busy);
    send(233,"\0\0\0\xe9\0",5);
    send(231,"\0\0\0\xe7\0\0\0\0",8);
    assert(stopped(time(NULL)) && !waiting_for_zero && busy);
    assert(!stopped(time(NULL)+4));
    speed=speedlock=-1;
    busy=check_off=waiting_for_zero=0;
    memset(samples,0,sizeof samples);
    h->parcel_bytes=read_sample;
}
int main(void){
    CicFwHostV1 h={0};
    unsigned id;
    char list[32][CICFW_ROW_MAX];
    cic_lang=4;
    h.log=capture;h.refresh=refresh;h.parcel_bytes=read_sample;
    host=&h;
    real_parcels(&h);
    logs=refreshes=0;
    assert(api.data_mask==(14|CICFW_DATA_LANGUAGE));
    for(id=231;id<=233;id++){
        assert(event(NULL,2,id,"ABCD"));
        assert(speed==-1);
        assert(event(NULL,2,id,NULL));
        assert(speed==-1);
    }
    assert(!event(NULL,2,237,"ABCD"));
    assert(!event(NULL,1,231,"ABCD"));
    assert(logs==6 && refreshes>=3);
    h.data_dir=".";
    strcpy(preference,"./monitor.cfg");
    assert(!load_auto() && !save_auto(1) && load_auto());
    strcpy(language_file,"./language.cfg");
    assert(load_language()==LANG_AUTO && !save_language(LANG_IT) && load_language()==LANG_IT);
    assert(!save_char(language_file,'x') && load_language()==LANG_AUTO);
    {
        static const unsigned cic[]={0,1,2,3,4,5,6,9,15,16,7,8,14,17,18,19,240},want[]={LANG_EN,LANG_DE,LANG_EN,LANG_EN,LANG_ES,LANG_IT,LANG_FR,LANG_EN,LANG_FR,LANG_ES,LANG_NL,LANG_NL,LANG_PT,LANG_RU,LANG_PL,LANG_EN,LANG_EN};
        for(id=0;id<17;id++) { cic_lang=cic[id]; assert(lang_now()==want[id]); }
        cic_lang=4;
    }
    initialized=1;
    current.lmv=-1;
    choose(NULL,TOGGLE);
    assert(busy && monitoring && check_off && waiting_for_zero && !automatic);
    assert(event(NULL,2,231,"\0\0\0\1"));
    assert(event(NULL,2,231,"\0\0\0\0"));
    assert(busy && !waiting_for_zero && !clear_job);
    choose(NULL,TOGGLE);
    assert(!check_on && !check_off && !monitoring);
    choose(NULL,AUTO);
    assert(automatic && monitoring && dirty && check_off && !check_on);
    choose(NULL,AUTO);
    assert(!automatic && check_off && monitoring);
    choose(NULL,TOGGLE);
    assert(!check_off && !check_on && !monitoring);
    current.lmv=0;
    refresh_monitoring();
    assert(monitoring);
    choose(NULL,TOGGLE);
    assert(check_on && !check_off);
    choose(NULL,TOGGLE);
    assert(!check_on && !check_off);
    current.lmv=-1;
    refresh_monitoring();
    current.clutch=0x02;
    current.lmv=-1;
    assert(!strcmp(clutch_label(0x32,1),"Desactivado"));
    assert(event(NULL,2,231,"\0\0\0\0"));
    current.transfer_id=0x950;
    current.fault_count=3;
    assert(rows(NULL,list,32)==7 && !strcmp(list[1],"Velocidad: 0 km/h"));
    assert(!strcmp(list[TOGGLE],"Desactivar xDrive"));
    current.lmv=0;
    assert(rows(NULL,list,32)==7 && !strcmp(list[TOGGLE],"Activar xDrive"));
    current.lmv=-1;
    assert(!strcmp(list[FAULTS],"Averías del DSC: 3"));
    assert(!strcmp(list[VTG],"Caja de transferencia"));
    /* The label is the state of the car while a disable is kept up. */
    check_off=1;current.lmv=0;
    rows(NULL,list,32);
    assert(!strcmp(list[TOGGLE],"Activar xDrive"));
    current.lmv=1;
    rows(NULL,list,32);
    assert(!strcmp(list[TOGGLE],"Cancelar cambio"));
    check_off=0;notice=LMV_REJECTED;last_nrc=0x22;
    assert(rows(NULL,list,32)==8 && !strcmp(list[TOGGLE],"Desactivar xDrive"));
    assert(!strcmp(list[7],"Rechazado por el coche (22)"));
    notice=LMV_NONE;
    /* No LMV function: neither row does anything. */
    current.uds=1;current.lmv=-1;current.dsc_id=0xf9999;current.transfer_id=0xf1480;busy=0;
    rows(NULL,list,32);
    assert(strstr(list[TOGGLE],"no en este coche") && strstr(list[AUTO],"no disponible"));
    choose(NULL,TOGGLE);
    choose(NULL,AUTO);
    assert(!busy && !check_off && !check_on && !automatic);
    /* LMV_84: asked first, only at zero speed, never at startup. */
    current.uds=0;current.dsc_id=0xbca;current.transfer_id=0x1230;
    choose(NULL,AUTO);
    assert(!automatic);
    choose(NULL,TOGGLE);
    assert(confirm_bench && !check_off && rows(NULL,list,32)==5);
    choose(NULL,2);
    assert(confirm_bench && !check_off);
    choose(NULL,0);
    assert(!confirm_bench && !check_off);
    choose(NULL,TOGGLE);
    event(NULL,2,231,"\0\0\0\1");
    assert(!confirm_bench);
    choose(NULL,TOGGLE);
    assert(!confirm_bench && notice==LMV_STOPPED);
    event(NULL,2,231,"\0\0\0\0");
    choose(NULL,TOGGLE);
    choose(NULL,4);
    assert(!confirm_bench && check_off && bench_ok && busy);
    /* Attempts: a rejection ends a request, silence is tried three times. */
    settle(0,LMV_STOPPED,&current,1);
    assert(!check_off && notice==LMV_STOPPED);
    current.dsc_id=0xbc1;current.transfer_id=0x950;
    ask(0,0);settle(0,LMV_REJECTED,&current,0);
    assert(!check_off && notice==LMV_REJECTED && !forced);
    ask(0,0);settle(0,LMV_FAILED,&current,0);settle(0,LMV_FAILED,&current,0);
    assert(check_off);
    settle(0,LMV_FAILED,&current,0);
    current.lmv=-1;
    assert(!check_off && forced && toggle_action()==DO_ENABLE);
    ask(0,1);settle(0,LMV_REJECTED,&current,0);
    assert(check_off);
    settle(0,LMV_OK,&current,0);
    assert(check_off && notice==LMV_NONE && !attempts);
    ask(1,0);settle(1,LMV_OK,&current,0);
    assert(!check_on && !forced);
    current.dsc_id=0;bench_ok=0;notice=LMV_NONE;again=0;
    speed=1003;
    rows(NULL,list,32);
    assert(!strcmp(list[1],"Velocidad: 100 km/h"));
    speed=5;
    rows(NULL,list,32);
    assert(!strcmp(list[1],"Velocidad: 0.5 km/h"));
    speed=0;
    speed_time-=10;
    assert(rows(NULL,list,2)==2 && strstr(list[1],DASH));
    busy=dirty=0;
    choose(NULL,LANGUAGE);
    choose(NULL,LANGUAGE);
    choose(NULL,LANGUAGE);
    assert(lang_choice==LANG_DE && dirty==SAVE_LANGUAGE && !busy);
    assert(rows(NULL,list,32)==7 && !strcmp(list[LANGUAGE],"Sprache: Deutsch") && !strcmp(list[VTG],"Verteilergetriebe"));
    lang_choice=LANG_AUTO;
    choose(NULL,VTG);
    assert(details && busy);
    assert(event(NULL,CICFW_MOD_EV_BACK_POLICY,6,NULL)==CICFW_BACK_PROVIDED);
    put_value(&current.vtg,OIL_TEMP,82);
    assert(rows(NULL,list,32)>=18 && !strcmp(list[0],"Volver"));
    assert(strstr(list[7],"82"));
    assert(event(NULL,2,238,"\0\0\0\2"));
    assert(rows(NULL,list,32)>=18 && !strcmp(list[0],"Back"));
    assert(strstr(list[7],"Oil temperature"));
    busy=0;
    choose(NULL,1);
    assert(busy);
    choose(NULL,0);
    assert(!details && rows(NULL,list,32)>=7 && !strcmp(list[VTG],"Transfer case"));
    assert(event(NULL,2,238,"\0\0\0\4"));
    choose(NULL,VTG);
    assert(queued);
    choose(NULL,0);
    assert(!queued && !details);
    choose(NULL,FAULTS);
    assert(fault_page && busy);
    busy=0;
    choose(NULL,2);
    assert(!confirm_clear && !clear_job);
    event(NULL,2,231,"\0\0\0\0");
    choose(NULL,2);
    assert(confirm_clear && !clear_job);
    choose(NULL,0);
    assert(!confirm_clear && !clear_job);
    choose(NULL,2);
    event(NULL,2,231,"\0\0\0\1");
    assert(!confirm_clear && !clear_job);
    event(NULL,2,231,"\0\0\0\0");
    choose(NULL,2);
    choose(NULL,2);
    assert(confirm_clear && !clear_job);
    assert(rows(NULL,list,32)==5 && strstr(list[4],"Confirmar"));
    choose(NULL,4);
    assert(clear_job && busy && result==CLEAR_WORKING);
    return 0;
}
