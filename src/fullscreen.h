/* Full-screen front end. rows() and choose() stay the only logic; the renderer process only draws them.
 * If it cannot run, the classic BMW list comes back. */
#include "look.h"
#include "turn.h"
#include <fcntl.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

static pthread_t ui_thread;
static pthread_mutex_t ui_lock=PTHREAD_MUTEX_INITIALIZER;
static int ui_running,ui_stop,ui_shown,ui_failed,ui_focus,ui_page;
/* The main page starts on the switch. A second push that was meant for the menu or for Back must not turn it. */
#define SETTLE_MS 700
static long ui_page_at=-SETTLE_MS;
/* The entry goes straight to the full screen. Not while the CIC is still opening the page: after TURN_MS, on the
 * HMI thread. Where that is not possible, with the first car data after LAUNCH_MS, which a parked car may not
 * send; without data in time the row "Open xDrive" stays. */
#define TURN_MS 250
#define LAUNCH_MS 200
#define LAUNCH_LIMIT_MS 3000
static int ui_opened=1,ui_launching; /* entered from the BMW menu; waiting to go full screen */
static long ui_opened_at;
static int ui_turn; /* the rows are asked for by launch_turn(), on the HMI thread */
static long ui_now(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC,&t);
    return (long)t.tv_sec*1000+t.tv_nsec/1000000;
}
/* Right before the first rows of an entry CFW repeats the language it knows, as plain bytes instead of a
 * Parcel of the CIC (cf_mod_language). That tells an entry from a return or a repaint. */
static int ui_entry(uint32_t kind,uint32_t id,const void *parcel)
{
    return kind==CICFW_MOD_EV_DATA_UPDATE && id==238 && parcel && !memcmp(parcel,"\0\1\0\0\0",5);
}

static int ui_usable(void)
{
    unsigned need=CICFW_HOST_CAP_KEY|CICFW_HOST_CAP_VISIBILITY;
    return !ui_failed && host->struct_size>=offsetof(CicFwHostV1,request_leave_fullscreen)+sizeof host->request_leave_fullscreen &&
        (host->capabilities&need)==need && host->enter_fullscreen && host->request_leave_fullscreen && host->dir;
}

static int page_now(void)
{
    int p;
    pthread_mutex_lock(&state_lock);
    p=confirm_clear || confirm_bench?XD_CONFIRM:fault_page?XD_FAULT:details?XD_VTG:XD_MAIN;
    pthread_mutex_unlock(&state_lock);
    return p;
}

/* A new page always starts on its first row (Back or Cancel), so a double push cannot confirm. The main page
 * comes back on the row that was left; its state and speed are part of the car and cannot be chosen. */
static void sync_page(void)
{
    int p=page_now();
    if(p!=ui_page) {
        ui_focus=p!=XD_MAIN?0:ui_page==XD_FAULT?FAULTS:ui_page==XD_VTG?VTG:TOGGLE;
        ui_page=p;
        ui_page_at=ui_now();
    }
    if(p==XD_MAIN && ui_focus<TOGGLE) ui_focus=TOGGLE;
    if(p==XD_MAIN && ui_focus>LANGUAGE) ui_focus=LANGUAGE;
}
/* The reader follows the torque while the car is on the screen. */
static void car_watch(int on)
{
    pthread_mutex_lock(&state_lock);
    if(car_shown!=on) { car_shown=on; if(on) torque_due=0; pthread_cond_signal(&wake); }
    pthread_mutex_unlock(&state_lock);
}

static void *ui_main(void *unused)
{
    static char text[XD_ROWS][CICFW_ROW_MAX];
    static XdMsg sent[XD_ROWS],head,car[XD_CAR_TEXTS],car_sent[XD_CAR_TEXTS];
    static int style[XD_ROWS];
    int pair[2],i,n,old=0,was=0,status;
    char path[1200],fd[16],parent[24];
    pid_t pid;
    (void)unused;
    if(socketpair(AF_UNIX,SOCK_DGRAM,0,pair)) goto failed;
    snprintf(path,sizeof path,"%s/renderer",host->dir);
    snprintf(fd,sizeof fd,"%d",pair[1]);
    snprintf(parent,sizeof parent,"%ld",(long)getpid());
    pid=fork();
    if(pid==0) {
        long max=sysconf(_SC_OPEN_MAX);
        for(i=3;i<(max<0?1024:max);i++) if(i!=pair[1]) close(i);
        execl(path,path,fd,parent,(char *)0);
        _exit(127);
    }
    close(pair[1]);
    if(pid<0) { close(pair[0]); goto failed; }
    fcntl(pair[0],F_SETFL,O_NONBLOCK);
    for(;;) {
        int stop,shown,focus,page,letters;
        XdMsg m;
        if(waitpid(pid,&status,WNOHANG)==pid) { close(pair[0]); car_watch(0); record("Full screen ended; using the BMW list"); goto failed; }
        n=rows(&current,text,XD_ROWS);
        pthread_mutex_lock(&ui_lock);
        sync_page();
        if(ui_focus>=n) ui_focus=n?n-1:0;
        stop=ui_stop; shown=ui_shown; focus=ui_focus; page=ui_page;
        pthread_mutex_unlock(&ui_lock);
        if(stop) break;
        car_watch(shown && page==XD_MAIN);
        memset(&m,0,sizeof m);
        pthread_mutex_lock(&state_lock);
        letters=lang_now()>LANG_IT?XD_LETTERS:0;
        for(i=0;i<n;i++) style[i]=row_style(page,i)|letters;
        m.kind=XD_TITLE; m.page=page; m.style=letters;
        snprintf(m.text,sizeof m.text,"%s",page_title(page));
        for(i=0;i<XD_CAR_TEXTS;i++) { car_message(i,&car[i]); car[i].style=letters; }
        pthread_mutex_unlock(&state_lock);
        if(shown && (!was || memcmp(&m,&head,sizeof m)) && send(pair[0],&m,sizeof m,0)==sizeof m) head=m;
        if(shown && page==XD_MAIN) for(i=0;i<XD_CAR_TEXTS;i++)
            if((!was || memcmp(&car[i],&car_sent[i],sizeof m)) && send(pair[0],&car[i],sizeof m,0)==sizeof m) car_sent[i]=car[i];
        if(shown) {
            for(i=0;i<n;i++) {
                memset(&m,0,sizeof m);
                m.kind=XD_ROW; m.index=i; m.count=n; m.focus=focus; m.page=page; m.style=style[i];
                snprintf(m.text,sizeof m.text,"%s",text[i]);
                if(!was || n!=old || memcmp(&m,&sent[i],sizeof m)) {
                    if(send(pair[0],&m,sizeof m,0)!=sizeof m) break;
                    sent[i]=m;
                }
            }
            if(!was) { memset(&m,0,sizeof m); m.kind=XD_SHOW; if(send(pair[0],&m,sizeof m,0)==sizeof m && i==n) was=1; }
            old=n;
        } else if(was) {
            memset(&m,0,sizeof m); m.kind=XD_HIDE;
            if(send(pair[0],&m,sizeof m,0)==sizeof m) was=0;
        }
        usleep(50000);
    }
    car_watch(0);
    close(pair[0]);
    kill(pid,SIGTERM);
    while(waitpid(pid,&status,0)<0 && errno==EINTR) {}
    return NULL;
failed:
    pthread_mutex_lock(&ui_lock);
    ui_failed=1; ui_shown=0;
    pthread_mutex_unlock(&ui_lock);
    host->request_leave_fullscreen(host->ctx);
    return NULL;
}

static void ui_key(const CicFwKeyEventV1 *k)
{
    static char text[XD_ROWS][CICFW_ROW_MAX];
    int n,row=-1,step=0;
    if(k->struct_size<sizeof *k || !k->pressed) return;
    n=rows(&current,text,XD_ROWS);
    pthread_mutex_lock(&ui_lock);
    if(!ui_shown) { pthread_mutex_unlock(&ui_lock); return; }
    sync_page();
    if(k->key==CICFW_KEY_CW || k->key==CICFW_KEY_DOWN) step=1;
    else if(k->key==CICFW_KEY_CCW || k->key==CICFW_KEY_UP) step=-1;
    if(step && ui_page==XD_CONFIRM) ui_focus=step>0?4:0; /* two buttons, the rest is text */
    else ui_focus+=step;
    if(ui_focus>=n) ui_focus=n-1;
    if(ui_focus<0) ui_focus=0;
    sync_page(); /* within the rows of the main page */
    if(k->key==CICFW_KEY_PUSH && !(ui_page==XD_MAIN && ui_focus==TOGGLE && ui_now()-ui_page_at<SETTLE_MS)) row=ui_focus;
    if(k->key==CICFW_KEY_BACK) {
        if(ui_page==XD_MAIN) host->request_leave_fullscreen(host->ctx);
        else row=0; /* Back, or Cancel */
    }
    pthread_mutex_unlock(&ui_lock);
    if(row>=0) {
        choose(&current,row);
        pthread_mutex_lock(&ui_lock);
        sync_page();
        pthread_mutex_unlock(&ui_lock);
    }
}

static void ui_open(void);
/* CFW asks for the rows only while the entry of xDrive is still in front, so that nothing opens over another menu. */
static void launch_turn(void)
{
    ui_turn=1;
    if(host->refresh) host->refresh(host->ctx);
    ui_turn=0;
}
static int ui_rows(void *p,char out[][CICFW_ROW_MAX],int max)
{
    int opened,go;
    if(!ui_usable()) return rows_for(1,out,max);
    (void)p;
    if(max<1) return 0;
    pthread_mutex_lock(&ui_lock);
    opened=ui_opened;
    if(opened) { ui_opened=0; ui_launching=1; ui_opened_at=ui_now(); }
    go=ui_turn && ui_launching && !ui_shown;
    pthread_mutex_unlock(&ui_lock);
    if(opened) turn_after(host->native_app,launch_turn,TURN_MS);
    if(go) ui_open();
    pthread_mutex_lock(&state_lock);
    bmw_list=1;
    snprintf(out[0],CICFW_ROW_MAX,"%s",T("Open xDrive","Abrir xDrive","xDrive \xc3\xb6" "ffnen","Ouvrir xDrive","Apri xDrive",
                "xDrive openen","Abrir xDrive","Otwórz xDrive","Открыть xDrive"));
    if(lang_now()==LANG_PL) lang_plain(out[0]);
    bmw_list=0;
    pthread_mutex_unlock(&state_lock);
    return 1;
}

static void ui_open(void)
{
    int go;
    pthread_mutex_lock(&ui_lock);
    ui_launching=0;
    if(!ui_running) { ui_stop=0; ui_running=!pthread_create(&ui_thread,NULL,ui_main,NULL); }
    ui_shown=ui_running;
    ui_focus=0;
    ui_page_at=ui_now();
    go=ui_running;
    pthread_mutex_unlock(&ui_lock);
    if(go) host->enter_fullscreen(host->ctx);
}

static int ui_choose(void *p,int row)
{
    if(!ui_usable()) return choose(p,row);
    if(!row) ui_open();
    return CICFW_SEL_STAY;
}

static int32_t ui_event(void *self,uint32_t kind,uint32_t id,const void *parcel)
{
    int32_t handled;
    if(ui_usable()) {
        int entry=ui_entry(kind,id,parcel),go=0;
        long age;
        pthread_mutex_lock(&ui_lock);
        if(entry) ui_opened=1;
        else if(kind==CICFW_MOD_EV_FOCUS) ui_opened=ui_launching=0; /* back from the full screen */
        else if(kind==CICFW_MOD_EV_DATA_UPDATE && ui_launching) {
            age=ui_now()-ui_opened_at;
            go=age>=LAUNCH_MS && age<=LAUNCH_LIMIT_MS && !ui_shown;
            if(age>LAUNCH_LIMIT_MS) ui_launching=0;
        }
        pthread_mutex_unlock(&ui_lock);
        if(go) {
            handled=event(self,kind,id,parcel);
            ui_open();
            return handled;
        }
        if(kind==CICFW_MOD_EV_KEY && parcel) { ui_key((const CicFwKeyEventV1 *)parcel); return 1; }
        if(kind==CICFW_MOD_EV_BACK_POLICY) return 0;
        if(kind==CICFW_MOD_EV_VISIBILITY) {
            pthread_mutex_lock(&ui_lock);
            ui_shown=id!=0 && ui_running;
            pthread_mutex_unlock(&ui_lock);
        }
    }
    return event(self,kind,id,parcel);
}

static void ui_close(void *p)
{
    pthread_mutex_lock(&ui_lock);
    ui_stop=1;
    pthread_mutex_unlock(&ui_lock);
    if(ui_running) pthread_join(ui_thread,NULL);
    ui_running=ui_failed=ui_shown=ui_launching=0;
    ui_opened=1;
    stop(p);
}
