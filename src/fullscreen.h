/* Full-screen front end. rows() and choose() stay the only logic; the renderer process only draws them.
 * If it cannot run, the classic BMW list comes back. */
#include "look.h"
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
    p=confirm_clear?XD_CONFIRM:fault_page?XD_FAULT:details?XD_VTG:XD_MAIN;
    pthread_mutex_unlock(&state_lock);
    return p;
}

/* A new page always starts on its first row (Back or Cancel), so a double push cannot confirm. */
static void sync_page(void)
{
    int p=page_now();
    if(p!=ui_page) { ui_page=p; ui_focus=0; }
}

static void *ui_main(void *unused)
{
    static char text[XD_ROWS][CICFW_ROW_MAX];
    static XdMsg sent[XD_ROWS],head;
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
        int stop,shown,focus,page;
        XdMsg m;
        if(waitpid(pid,&status,WNOHANG)==pid) { close(pair[0]); record("Full screen ended; using the BMW list"); goto failed; }
        n=rows(&current,text,XD_ROWS);
        pthread_mutex_lock(&ui_lock);
        sync_page();
        if(ui_focus>=n) ui_focus=n?n-1:0;
        stop=ui_stop; shown=ui_shown; focus=ui_focus; page=ui_page;
        pthread_mutex_unlock(&ui_lock);
        if(stop) break;
        memset(&m,0,sizeof m);
        pthread_mutex_lock(&state_lock);
        for(i=0;i<n;i++) style[i]=row_style(page,i);
        m.kind=XD_TITLE; m.page=page;
        snprintf(m.text,sizeof m.text,"%s",page_title(page));
        pthread_mutex_unlock(&state_lock);
        if(shown && (!was || memcmp(&m,&head,sizeof m)) && send(pair[0],&m,sizeof m,0)==sizeof m) head=m;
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
    if(k->key==CICFW_KEY_PUSH) row=ui_focus;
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

static int ui_rows(void *p,char out[][CICFW_ROW_MAX],int max)
{
    if(!ui_usable()) return rows(p,out,max);
    if(max<1) return 0;
    pthread_mutex_lock(&state_lock);
    snprintf(out[0],CICFW_ROW_MAX,"%s",T("Open xDrive","Abrir xDrive","xDrive \xc3\xb6" "ffnen","Ouvrir xDrive","Apri xDrive"));
    pthread_mutex_unlock(&state_lock);
    return 1;
}

static int ui_choose(void *p,int row)
{
    if(!ui_usable()) return choose(p,row);
    if(row) return CICFW_SEL_STAY;
    pthread_mutex_lock(&ui_lock);
    if(!ui_running) { ui_stop=0; ui_running=!pthread_create(&ui_thread,NULL,ui_main,NULL); }
    ui_shown=ui_running;
    ui_focus=0;
    pthread_mutex_unlock(&ui_lock);
    if(ui_running) host->enter_fullscreen(host->ctx);
    return CICFW_SEL_STAY;
}

static int32_t ui_event(void *self,uint32_t kind,uint32_t id,const void *parcel)
{
    if(ui_usable()) {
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
    ui_running=ui_failed=ui_shown=0;
    stop(p);
}
